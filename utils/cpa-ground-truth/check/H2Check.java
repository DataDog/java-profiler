// Copyright 2026, Datadog, Inc.
import com.datadoghq.cpa.decode.JmcProfileDecoder;
import com.datadoghq.cpa.model.EdgeKind;
import com.datadoghq.cpa.model.LogicalEdge;
import com.datadoghq.cpa.model.ProfileData;
import com.datadoghq.cpa.model.TaskSegment;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.*;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.stream.Collectors;

/**
 * S9 (H2) wire-vs-truth facts per measure trace: event budget and anchor flags, sink edges into the
 * root, self-edges, root segments by thread pool, per-message tasks, edges to tasks that never emit;
 * the FORK sources of the S9Outbound tasks (outboundForkFrom: "root" or the forking task's type),
 * with -Dgt.s9.flow=inline (meta s9Flow), the edges into the inline response-flow stages and whether
 * the truth has them run inline by the query thread.
 * Usage: java -cp cpa-analyzer.jar H2Check.java <runDir> [budget=2000]
 * Writes <runDir>/h2check.json and h2check.txt only when truth.jsonl has S9 requests; verify_v2.py
 * turns them into the "h2 S9:" checks together with report.json.
 */
public class H2Check {
  static final Pattern KV = Pattern.compile("\"(\\w+)\":(\"[^\"]*\"|-?\\d+)");
  static final Pattern ARR = Pattern.compile("\"(\\w+)\":\\[([^\\]]*)\\]");
  static final int KNOWN_FLAGS = TaskSegment.FLAG_ANCHOR | TaskSegment.FLAG_READY_KNOWN;
  static final String GT = "gt.GroundTruth$";
  static final Set<String> MESSAGE_TYPES = Set.of(GT + "S9SerializingExecutor", GT + "S9MessagesAvailable");
  static final String TRANSPORT_PREFIX = "epollEventLoopGroup";
  static final List<String> FLOW_TYPES = List.of(GT + "S9ErrorResume", GT + "S9ResponseFlow");
  // the response flow runs inline right after the controller completes: allow scheduling noise
  static final long FLOW_INLINE_MAX_GAP_NS = 1_000_000;

  static Map<String, String> kv(String line) {
    Map<String, String> m = new LinkedHashMap<>();
    // drop arrays first so their elements are not read as keys
    Matcher x = KV.matcher(ARR.matcher(line).replaceAll(""));
    while (x.find()) {
      String v = x.group(2);
      m.put(x.group(1), v.startsWith("\"") ? v.substring(1, v.length() - 1) : v);
    }
    return m;
  }

  static Map<String, List<String>> arrays(String line) {
    Map<String, List<String>> m = new LinkedHashMap<>();
    Matcher x = ARR.matcher(line);
    while (x.find()) {
      List<String> l = new ArrayList<>();
      for (String e : x.group(2).split(",")) {
        if (!e.isEmpty()) l.add(e.startsWith("\"") ? e.substring(1, e.length() - 1) : e);
      }
      m.put(x.group(1), l);
    }
    return m;
  }

  record Batch(Map<String, String> kv, Map<String, List<String>> arr) {}

  static final class Req {
    Map<String, String> kv;
    Map<String, Map<String, String>> tasks = new LinkedHashMap<>();
    Map<String, Batch> batches = new LinkedHashMap<>();

    long l(String k) {
      return Long.parseLong(kv.get(k));
    }
  }

  static long offset;

  static double ms(long ns) {
    return ns / 1e6;
  }

  static String q(String s) {
    return "\"" + (s == null ? "" : s.replace("\\", "\\\\").replace("\"", "'")) + "\"";
  }

  static String poolOf(String thread) {
    if (thread == null) return "";
    int end = thread.length();
    while (end > 0 && Character.isDigit(thread.charAt(end - 1))) end--;
    return thread.substring(0, end);
  }

  public static void main(String[] args) throws Exception {
    Path run = Path.of(args[0]);
    int budget = args.length > 1 ? Integer.parseInt(args[1]) : 2000;
    int budgetMax = Math.max(budget, args.length > 2 ? Integer.parseInt(args[2]) : 20000);
    Map<String, String> clock = null, meta = null;
    Map<Long, Req> reqs = new LinkedHashMap<>();
    for (String line : Files.readAllLines(run.resolve("truth.jsonl"))) {
      Map<String, String> m = kv(line);
      String type = m.get("type");
      if ("meta".equals(type)) meta = m;
      if ("clock".equals(type) && "start".equals(m.get("label"))) clock = m;
      if (!"S9".equals(m.get("scenario")) || !"measure".equals(m.get("phase"))) continue;
      long lrs = Long.parseLong(m.get("localRootSpanId"));
      switch (type) {
        case "request" -> reqs.computeIfAbsent(lrs, k -> new Req()).kv = m;
        case "task" -> reqs.get(lrs).tasks.put(m.get("role"), m);
        case "s9batch" -> reqs.get(lrs).batches.put(m.get("role"), new Batch(m, arrays(line)));
        default -> {}
      }
    }
    if (reqs.isEmpty()) {
      System.out.println("no S9 measure requests: nothing to check");
      return;
    }
    offset = Long.parseLong(clock.get("epochNs")) - Long.parseLong(clock.get("nanoTime"));
    List<Path> jfrs;
    try (var s = Files.list(run.resolve("jfr"))) {
      jfrs = s.filter(p -> p.toString().endsWith(".jfr")).sorted().toList();
    }
    ProfileData d = new JmcProfileDecoder().decode(jfrs);
    long chunkMin = d.chunks.stream().mapToLong(c -> c.startNs()).min().orElse(0);
    Map<Long, List<TaskSegment>> segBy = d.segments.stream().collect(Collectors.groupingBy(TaskSegment::localRootSpanId));
    Map<Long, List<LogicalEdge>> edgeBy = d.edges.stream().collect(Collectors.groupingBy(LogicalEdge::localRootSpanId));

    StringBuilder json = new StringBuilder("{\"run\":" + q(run.getFileName().toString()) + ",\"budget\":" + budget
        + ",\"meta\":{" + meta.entrySet().stream().map(e -> q(e.getKey()) + ":" + q(e.getValue()))
            .collect(Collectors.joining(",")) + "},\"traces\":[");
    StringBuilder txt = new StringBuilder("run " + run + "\nbudget " + budget + "\n");
    boolean flowInline = meta != null && "inline".equals(meta.get("s9Flow"));
    String sep = "";
    int n = 0;
    for (var e : reqs.entrySet()) {
      long lrs = e.getKey();
      Req r = e.getValue();
      long rs = r.l("rootStartNs") + offset, re = r.l("rootEndNs") + offset;
      if (rs < chunkMin) continue; // before the first recorded chunk
      n++;
      List<TaskSegment> segs = segBy.getOrDefault(lrs, List.of());
      List<LogicalEdge> edges = edgeBy.getOrDefault(lrs, List.of());
      TaskSegment anchor = segs.stream().filter(s -> s.taskId() == 1 && s.isAnchor()).findFirst().orElse(null);
      Map<Integer, String> type = new HashMap<>();
      Map<Integer, Integer> segCount = new HashMap<>();
      for (TaskSegment s : segs) {
        if (s.isAnchor()) continue;
        type.putIfAbsent(s.taskId(), s.taskType());
        segCount.merge(s.taskId(), 1, Integer::sum);
      }
      Set<Integer> outbound = type.entrySet().stream().filter(x -> x.getValue().equals(GT + "S9Outbound"))
          .map(Map.Entry::getKey).collect(Collectors.toCollection(TreeSet::new));
      Set<Integer> query = type.entrySet().stream().filter(x -> x.getValue().equals(GT + "S9QueryService$$Lambda"))
          .map(Map.Entry::getKey).collect(Collectors.toCollection(TreeSet::new));
      long msgTasks = type.values().stream().filter(MESSAGE_TYPES::contains).count();
      Map<String, Integer> kinds = new TreeMap<>(), self = new TreeMap<>(), selfTypes = new TreeMap<>();
      List<String> sink = new ArrayList<>(), outboundForkFrom = new ArrayList<>();
      int sinkComplete = 0, sinkFromOutbound = 0;
      Set<Integer> unknown = new TreeSet<>();
      long lastEvent = Long.MIN_VALUE;
      for (LogicalEdge ed : edges) {
        kinds.merge(ed.kind().name(), 1, Integer::sum);
        lastEvent = Math.max(lastEvent, ed.timeNs());
        if (ed.fromTaskId() == ed.toTaskId()) {
          self.merge(ed.kind().name(), 1, Integer::sum);
          selfTypes.merge(type.getOrDefault(ed.fromTaskId(), "unknown").replace(GT, ""), 1, Integer::sum);
        }
        if (ed.kind() == EdgeKind.FORK && outbound.contains(ed.toTaskId())) {
          outboundForkFrom.add(q(ed.fromTaskId() == 1 ? "root" : type.getOrDefault(ed.fromTaskId(), "unknown").replace(GT, "")));
        }
        if (ed.toTaskId() == 1) {
          sink.add("{\"from\":" + ed.fromTaskId() + ",\"kind\":" + q(ed.kind().name()) + ",\"fromType\":"
              + q(type.getOrDefault(ed.fromTaskId(), ed.fromTaskId() == 0 ? "external" : "unknown")) + "}");
          if (ed.kind() == EdgeKind.COMPLETE) {
            sinkComplete++;
            if (outbound.contains(ed.fromTaskId())) sinkFromOutbound++;
          }
        }
        for (int id : new int[] {ed.fromTaskId(), ed.toTaskId()}) {
          if (id > 1 && !type.containsKey(id)) unknown.add(id);
        }
      }
      Map<String, Integer> rootSegs = new TreeMap<>();
      int rootTransport = 0;
      for (TaskSegment s : segs) {
        if (s.isAnchor()) continue;
        lastEvent = Math.max(lastEvent, s.endNs());
        if (s.taskId() == 1) {
          rootSegs.merge(poolOf(s.threadName()), 1, Integer::sum);
          if (s.threadName() != null && s.threadName().startsWith(TRANSPORT_PREFIX)) rootTransport++;
        }
      }
      int events = segs.size() + edges.size();
      // emitRoot sends the anchor and the root's COMPLETE sink edge outside the budget; the rest spends it,
      // and LogicalTraceState.tryEmit admits at most budget - 1 of them
      int regular = events - (anchor != null ? 1 : 0) - sinkComplete;
      boolean exhausted = regular >= budget - 1;
      int flags = anchor != null ? anchor.flags() : -1;
      boolean flagged = anchor != null && (flags & ~KNOWN_FLAGS) != 0;
      boolean budgetFlag = anchor != null && anchor.isBudgetExhaustedAnchor();
      // the anchor's ready time is the truncation time; it lies inside the root when the producer tells it
      boolean truncKnown = budgetFlag && anchor.hasReady() && anchor.readyNs() >= anchor.startNs()
          && anchor.readyNs() <= anchor.endNs();
      double stop = lastEvent == Long.MIN_VALUE ? 0 : (double) (lastEvent - rs) / (re - rs);

      // truth (harness validity and the truth timeline of the request)
      Batch msgs = r.batches.get("S9.message"), parts = r.batches.get("S9.part"), tr = r.batches.get("S9.transport");
      Map<String, String> ob = r.tasks.get("S9.outbound");
      boolean truthOk = ob != null && msgs != null && parts != null && tr != null
          && r.kv.get("responseThread").startsWith("default-eventLoopGroup")
          && r.kv.get("spanFinishThread").startsWith("default-eventLoopGroup")
          && r.kv.get("responseThread").equals(ob.get("thread"))
          && r.kv.get("transportThread").startsWith(TRANSPORT_PREFIX)
          && msgs.arr.get("startNs").size() == Integer.parseInt(r.kv.get("s9Messages"))
          && parts.arr.get("startNs").size() == Integer.parseInt(r.kv.get("s9Parts"))
          && r.l("responseCompleteNs") <= r.l("spanFinishNs") && r.l("responseCompleteNs") >= Long.parseLong(ob.get("startNs"))
          && Long.parseLong(ob.get("endNs")) <= r.l("spanFinishNs");
      long lastPartEnd = parts == null ? 0 : parts.arr.get("endNs").stream().mapToLong(Long::parseLong).max().orElse(0);
      long msgActive = msgs == null ? 0 : sumSpans(msgs.arr.get("startNs"), msgs.arr.get("endNs"));
      long ctxNs = tr == null ? 0 : sumSpans(tr.arr.get("ctxStartNs"), tr.arr.get("endNs"));
      long rootStartNano = r.l("rootStartNs");
      String flow = flowInline ? flowJson(r, type, edges) : "";

      json.append(sep).append("{\"localRootSpanId\":").append(q(Long.toUnsignedString(lrs)))
          .append(",\"index\":").append(r.kv.get("index"))
          .append(String.format(Locale.ROOT, ",\"truthRootMs\":%.3f", ms(re - rs)))
          .append(",\"events\":").append(events).append(",\"regularEvents\":").append(regular)
          .append(",\"segments\":").append(segs.size() - (anchor != null ? 1 : 0)).append(",\"edges\":").append(edges.size())
          .append(",\"anchor\":").append(anchor != null).append(",\"anchorFlags\":").append(flags)
          .append(",\"budgetMax\":").append(budgetMax).append(",\"budgetFlag\":").append(budgetFlag)
          .append(",\"truncKnown\":").append(truncKnown)
          .append(",\"exhausted\":").append(exhausted).append(",\"flagged\":").append(flagged)
          .append(String.format(Locale.ROOT, ",\"eventsStopFrac\":%.4f", stop))
          .append(",\"edgeKinds\":").append(obj(kinds)).append(",\"selfEdges\":").append(obj(self))
          .append(",\"selfEdgeTaskTypes\":").append(obj(selfTypes))
          .append(",\"sinkEdges\":[").append(String.join(",", sink)).append(']')
          .append(",\"sinkCompleteFromOutbound\":").append(sinkFromOutbound)
          .append(",\"outboundForkFrom\":").append(outboundForkFrom)
          .append(",\"outboundTaskIds\":").append(outbound).append(",\"queryTaskIds\":").append(query)
          .append(",\"rootSegmentsByPool\":").append(obj(rootSegs)).append(",\"rootTransportSegments\":").append(rootTransport)
          .append(",\"messageTasks\":").append(msgTasks).append(",\"recordedTasks\":").append(type.size())
          .append(",\"unknownTaskIds\":").append(unknown.size()).append(flow)
          .append(",\"truth\":{\"valid\":").append(truthOk)
          .append(",\"messages\":").append(r.kv.get("s9Messages")).append(",\"parts\":").append(r.kv.get("s9Parts"))
          .append(",\"transportThread\":").append(q(r.kv.get("transportThread")))
          .append(",\"responseThread\":").append(q(r.kv.get("responseThread")))
          .append(",\"spanFinishThread\":").append(q(r.kv.get("spanFinishThread")))
          .append(",\"lastTask\":\"S9.outbound\"")
          .append(String.format(Locale.ROOT,
              ",\"grpcCompleteMs\":%.3f,\"queryStartMs\":%.3f,\"lastPartEndMs\":%.3f,\"queryEndMs\":%.3f,\"outboundStartMs\":%.3f,"
                  + "\"responseCompleteMs\":%.3f,\"spanFinishMs\":%.3f,\"messageActiveMs\":%.3f,\"transportInContextMs\":%.3f}}",
              ms(r.l("grpcCompleteNs") - rootStartNano), ms(Long.parseLong(r.tasks.get("S9.query").get("startNs")) - rootStartNano),
              ms(lastPartEnd - rootStartNano), ms(Long.parseLong(r.tasks.get("S9.query").get("endNs")) - rootStartNano),
              ms(Long.parseLong(ob.get("startNs")) - rootStartNano), ms(r.l("responseCompleteNs") - rootStartNano),
              ms(r.l("spanFinishNs") - rootStartNano), ms(msgActive), ms(ctxNs)));
      sep = ",";
      txt.append(String.format(Locale.ROOT,
          "S9 #%s lrs %s: root %.1f ms, events %d (regular %d, exhausted %b, anchor flags %d), stop at %.0f%%, edges %s, self %s, "
              + "sink %s, root segs %s, message tasks %d, unknown ids %d, truth valid %b%n",
          r.kv.get("index"), Long.toUnsignedString(lrs), ms(re - rs), events, regular, exhausted, flags, stop * 100, kinds, self,
          sink, rootSegs, msgTasks, unknown.size(), truthOk));
    }
    json.append("]}");
    Files.writeString(run.resolve("h2check.json"), json);
    Files.writeString(run.resolve("h2check.txt"), txt);
    System.out.println("H2Check: " + n + " S9 measure traces inside the recorded chunks (of " + reqs.size() + ")");
  }

  /**
   * flow=inline: per flow stage type its recorded task ids and the edges into them ("KIND:fromType"),
   * and the truth that the response flow ran inline on the query thread right after the query ended.
   */
  static String flowJson(Req r, Map<Integer, String> type, List<LogicalEdge> edges) {
    StringBuilder sb = new StringBuilder(",\"flowStages\":{");
    String sep = "";
    for (String ft : FLOW_TYPES) {
      Set<Integer> ids = type.entrySet().stream().filter(x -> x.getValue().equals(ft)).map(Map.Entry::getKey)
          .collect(Collectors.toCollection(TreeSet::new));
      List<String> in = new ArrayList<>();
      for (LogicalEdge ed : edges) {
        if (ids.contains(ed.toTaskId())) {
          String from = ed.fromTaskId() == 0 ? "external" : ed.fromTaskId() == 1 ? "root"
              : type.getOrDefault(ed.fromTaskId(), "unknown").replace(GT, "");
          in.add(q(ed.kind().name() + ":" + from));
        }
      }
      sb.append(sep).append(q(ft.replace(GT, ""))).append(":{\"ids\":").append(ids).append(",\"in\":")
          .append(in).append('}');
      sep = ",";
    }
    Map<String, String> qt = r.tasks.get("S9.query"), ft = r.tasks.get("S9.responseFlow");
    long gap = Long.parseLong(ft.get("startNs")) - Long.parseLong(qt.get("endNs"));
    boolean inline = ft.get("thread").equals(qt.get("thread")) && gap >= 0 && gap <= FLOW_INLINE_MAX_GAP_NS;
    return sb.append(String.format(Locale.ROOT, "},\"flowTruth\":{\"inline\":%b,\"gapMs\":%.4f,\"thread\":%s}",
        inline, ms(gap), q(ft.get("thread")))).toString();
  }

  static long sumSpans(List<String> start, List<String> end) {
    long t = 0;
    for (int i = 0; i < start.size(); i++) t += Long.parseLong(end.get(i)) - Long.parseLong(start.get(i));
    return t;
  }

  static String obj(Map<String, Integer> m) {
    return m.entrySet().stream().map(e -> q(e.getKey()) + ":" + e.getValue()).collect(Collectors.joining(",", "{", "}"));
  }
}
