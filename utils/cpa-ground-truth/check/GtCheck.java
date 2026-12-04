// Copyright 2026, Datadog, Inc.
import com.datadoghq.cpa.decode.JmcProfileDecoder;
import com.datadoghq.cpa.model.LogicalEdge;
import com.datadoghq.cpa.model.ProfileData;
import com.datadoghq.cpa.model.Sample;
import com.datadoghq.cpa.model.SampleKind;
import com.datadoghq.cpa.model.TaskSegment;
import java.io.PrintStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.*;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.stream.Collectors;

/**
 * Compares the CPA wire (decoded by the analyzer's dd-jmc decoder) against truth.jsonl written by
 * the ground-truth app. Usage: java -cp cpa-analyzer.jar GtCheck.java <runDir> [phase]
 * Writes <runDir>/check.txt and <runDir>/check.json (per-trace rows for the timeline page).
 */
public class GtCheck {
  static final Pattern KV = Pattern.compile("\"(\\w+)\":(\"[^\"]*\"|-?\\d+)");

  static Map<String, String> parse(String line) {
    Map<String, String> m = new LinkedHashMap<>();
    Matcher x = KV.matcher(line);
    while (x.find()) {
      String v = x.group(2);
      m.put(x.group(1), v.startsWith("\"") ? v.substring(1, v.length() - 1) : v);
    }
    return m;
  }

  record Truth(Map<String, String> req, List<Map<String, String>> tasks, List<Map<String, String>> phases) {
    long l(String k) { return Long.parseLong(req.get(k)); }
  }

  static long offset; // epochNs - nanoTime

  static long ep(long nano) { return nano + offset; }

  static double ms(long ns) { return ns / 1e6; }

  static String f(double v) { return String.format(Locale.ROOT, "%.2f", v); }

  static double median(List<Double> v) {
    if (v.isEmpty()) return Double.NaN;
    List<Double> s = new ArrayList<>(v);
    Collections.sort(s);
    return s.get(s.size() / 2);
  }

  static double maxAbs(List<Double> v) {
    return v.stream().mapToDouble(Math::abs).max().orElse(Double.NaN);
  }

  static String stats(List<Double> v) {
    return v.isEmpty() ? "n/a" : "median " + f(median(v)) + " / max|.| " + f(maxAbs(v)) + " (n=" + v.size() + ")";
  }

  public static void main(String[] args) throws Exception {
    Path run = Path.of(args[0]);
    String phase = args.length > 1 ? args[1] : "measure";
    List<Map<String, String>> lines =
        Files.readAllLines(run.resolve("truth.jsonl")).stream().map(GtCheck::parse).toList();
    Map<String, String> clockStart = null, clockEnd = null, meta = null;
    Map<Long, Truth> truth = new LinkedHashMap<>();
    for (Map<String, String> m : lines) {
      switch (m.get("type")) {
        case "meta" -> meta = m;
        case "clock" -> {
          if ("start".equals(m.get("label"))) clockStart = m; else clockEnd = m;
        }
        case "request" -> truth.put(Long.parseLong(m.get("localRootSpanId")), new Truth(m, new ArrayList<>(), new ArrayList<>()));
        case "task" -> truth.get(Long.parseLong(m.get("localRootSpanId"))).tasks.add(m);
        case "vtphase" -> truth.get(Long.parseLong(m.get("localRootSpanId"))).phases.add(m);
        default -> {}
      }
    }
    offset = Long.parseLong(clockStart.get("epochNs")) - Long.parseLong(clockStart.get("nanoTime"));
    long offsetEnd = Long.parseLong(clockEnd.get("epochNs")) - Long.parseLong(clockEnd.get("nanoTime"));

    List<Path> jfrs;
    try (var s = Files.list(run.resolve("jfr"))) {
      jfrs = s.filter(p -> p.toString().endsWith(".jfr")).sorted().toList();
    }
    ProfileData d = new JmcProfileDecoder().decode(jfrs);
    Map<Long, List<TaskSegment>> segBy = d.segments.stream().collect(Collectors.groupingBy(TaskSegment::localRootSpanId));
    Map<Long, List<LogicalEdge>> edgeBy = d.edges.stream().collect(Collectors.groupingBy(LogicalEdge::localRootSpanId));
    Map<Long, List<Sample>> sampleBy =
        d.samples.stream().filter(s -> s.localRootSpanId() != 0).collect(Collectors.groupingBy(Sample::localRootSpanId));

    StringBuilder out = new StringBuilder();
    List<Sample> byTime = new ArrayList<>(d.samples);
    byTime.sort(Comparator.comparingLong(Sample::timeNs));
    long[] times = byTime.stream().mapToLong(Sample::timeNs).toArray();
    boolean anyVt = truth.values().stream().anyMatch(t -> isVt(t.req.get("scenario")));
    StringBuilder json = new StringBuilder("{\"run\":\"" + run.getFileName() + "\",\"traces\":[");
    out.append("run ").append(run).append('\n');
    out.append("meta ").append(meta).append('\n');
    out.append("jfr files ").append(jfrs.size()).append(", chunks ").append(d.chunks.size()).append('\n');
    out.append("decoded events (dd-jmc): ").append(d.eventCounts).append('\n');
    out.append("LogicalTask events ").append(d.segments.size()).append(" (anchors ").append(d.anchorCount())
        .append(", active segments ").append(d.activeSegmentCount()).append("), LogicalEdge events ")
        .append(d.edges.size()).append('\n');
    long withTask = d.samples.stream().filter(s -> s.taskId() != 0).count();
    long withAc = d.samples.stream().filter(s -> s.activeCount() != 0).count();
    out.append("samples ").append(d.samples.size()).append(" (taskId!=0: ").append(withTask)
        .append(", activeCount!=0: ").append(withAc).append(")\n");
    out.append("clock offset drift start->end (ms): ").append(f(ms(offsetEnd - offset))).append('\n');
    long chunkMin = d.chunks.stream().mapToLong(c -> c.startNs()).min().orElse(0);
    out.append("phase analysed: ").append(phase).append("\n\n");

    Map<String, List<Truth>> byScenario = new TreeMap<>();
    for (Truth t : truth.values()) {
      if (phase.equals("all") || phase.equals(t.req.get("phase"))) {
        byScenario.computeIfAbsent(t.req.get("scenario"), k -> new ArrayList<>()).add(t);
      }
    }
    boolean firstJson = true;
    for (var e : byScenario.entrySet()) {
      String sc = e.getKey();
      List<Truth> reqs = e.getValue();
      int nAnchor = 0, nAny = 0, nCovered = 0;
      List<Double> rootDurErr = new ArrayList<>(), rootStartErr = new ArrayList<>(), rootTruthDur = new ArrayList<>(),
          anchorDur = new ArrayList<>(), rootActive = new ArrayList<>();
      Map<String, RoleStats> roles = new LinkedHashMap<>();
      Map<String, Integer> edgeHist = new TreeMap<>();
      Map<String, Integer> acHist = new TreeMap<>();
      Map<String, Integer> segCountHist = new TreeMap<>();
      for (Truth t : reqs) {
        long lrs = Long.parseLong(t.req.get("localRootSpanId"));
        long rs = ep(t.l("rootStartNs")), re = ep(t.l("rootEndNs"));
        if (rs < chunkMin) continue; // before the first recorded chunk
        nCovered++;
        List<TaskSegment> segs = segBy.getOrDefault(lrs, List.of());
        List<LogicalEdge> edges = edgeBy.getOrDefault(lrs, List.of());
        boolean vt = isVt(sc);
        List<Sample> samples = sampleBy.getOrDefault(lrs, List.of());
        if (vt) samples = vtSamples(samples, byTime, times, rs - 1_000_000L, re + 5_000_000L);
        if (!segs.isEmpty() || !edges.isEmpty()) nAny++;
        TaskSegment anchor = segs.stream().filter(s -> s.taskId() == 1 && s.isAnchor()).findFirst().orElse(null);
        rootTruthDur.add(ms(re - rs));
        if (anchor != null) {
          nAnchor++;
          anchorDur.add(ms(anchor.endNs() - anchor.startNs()));
          rootDurErr.add(ms((anchor.endNs() - anchor.startNs()) - (re - rs)));
          rootStartErr.add(ms(anchor.startNs() - rs));
        }
        double ra = segs.stream().filter(s -> s.taskId() == 1 && !s.isAnchor()).mapToDouble(s -> ms(s.endNs() - s.startNs())).sum();
        rootActive.add(ra);
        segCountHist.merge(segs.size() + " LogicalTask / " + edges.size() + " edges", 1, Integer::sum);
        // map taskId -> role
        Map<Integer, String> idRole = new HashMap<>();
        idRole.put(1, "root");
        Map<String, List<TaskSegment>> byType = segs.stream().filter(s -> s.taskId() != 1)
            .collect(Collectors.groupingBy(TaskSegment::taskType, LinkedHashMap::new, Collectors.toList()));
        // S2: the Callable type is S2Submit for all 4 jobs: match by start order
        List<Map<String, String>> tasks = new ArrayList<>(t.tasks);
        tasks.sort(Comparator.comparingLong(m -> Long.parseLong(m.get("startNs"))));
        Map<String, Integer> used = new HashMap<>();
        StringBuilder tj = new StringBuilder();
        for (Map<String, String> tk : tasks) {
          String role = tk.get("role").replaceAll("#\\d+", "");
          String cls = tk.get("taskClass");
          List<TaskSegment> cands = byType.getOrDefault(cls, List.of());
          if (cands.isEmpty() && sc.equals("S2")) cands = byType.getOrDefault("gt.GroundTruth$S2Submit", List.of());
          String matchedBy = cands.isEmpty() ? "none" : "class";
          if (vt && cands.isEmpty()) {
            // no task of the class (e.g. typed by a FutureTask subclass): take the task the code's samples ran as
            String cs = cls.substring(cls.lastIndexOf('$') + 1);
            Integer ran = samples.stream().filter(x -> x.localRootSpanId() == lrs && x.taskId() > 1 && work(x).equals(cs))
                .collect(Collectors.groupingBy(Sample::taskId, Collectors.counting())).entrySet().stream()
                .max(Map.Entry.comparingByValue()).map(Map.Entry::getKey).orElse(null);
            if (ran != null) {
              cands = segs.stream().filter(x -> x.taskId() == ran).toList();
              matchedBy = "samples";
            }
          }
          cands = vt ? vtTasks(cands) : cands.stream().sorted(Comparator.comparingLong(TaskSegment::startNs)).toList();
          int k = used.merge(cls, 1, Integer::sum) - 1;
          RoleStats rsx = roles.computeIfAbsent(role, r -> new RoleStats());
          rsx.n++;
          long ts = ep(Long.parseLong(tk.get("startNs"))), te = ep(Long.parseLong(tk.get("endNs")));
          long sub = ep(Long.parseLong(tk.get("submitNs")));
          if (k < cands.size()) {
            TaskSegment s = cands.get(k);
            rsx.found++;
            idRole.put(s.taskId(), role);
            rsx.durErr.add(ms((s.endNs() - s.startNs()) - (te - ts)));
            rsx.startErr.add(ms(s.startNs() - ts));
            if (s.hasReady()) {
              rsx.readyKnown++;
              rsx.recQueue.add(ms(s.startNs() - s.readyNs()));
            }
            rsx.truthQueueFromSubmit.add(ms(ts - sub));
            rsx.pools.merge(s.poolId(), 1, Integer::sum);
            if (s.threadName() != null && s.threadName().equals(tk.get("thread"))) rsx.threadMatch++;
            tj.append(String.format(Locale.ROOT,
                "{\"role\":\"%s\",\"taskId\":%d,\"truthStartMs\":%.3f,\"truthEndMs\":%.3f,\"truthSubmitMs\":%.3f,\"recStartMs\":%.3f,\"recEndMs\":%.3f,\"recReadyMs\":%s,\"thread\":\"%s\",\"pool\":\"%s\"},",
                tk.get("role"), s.taskId(), ms(ts - rs), ms(te - rs), ms(sub - rs), ms(s.startNs() - rs), ms(s.endNs() - rs),
                s.hasReady() ? f(ms(s.readyNs() - rs)) : "null", tk.get("thread"), s.poolId()));
            if (vt) vtTaskJson(tj, t, tk, rs, matchedBy);
          } else {
            tj.append(String.format(Locale.ROOT,
                "{\"role\":\"%s\",\"taskId\":null,\"truthStartMs\":%.3f,\"truthEndMs\":%.3f,\"truthSubmitMs\":%.3f,\"thread\":\"%s\"},",
                tk.get("role"), ms(ts - rs), ms(te - rs), ms(sub - rs), tk.get("thread")));
            if (vt) vtTaskJson(tj, t, tk, rs, matchedBy);
          }
        }
        // segments of unknown type (not one of our Work classes and not root)
        for (TaskSegment s : segs) {
          if (!idRole.containsKey(s.taskId())) {
            String r = "other:" + s.taskType().replace("gt.GroundTruth$", "");
            idRole.put(s.taskId(), r);
            roles.computeIfAbsent(r, x -> new RoleStats()).found++;
          }
        }
        for (LogicalEdge ed : edges) {
          String from = ed.fromTaskId() == 0 ? "external" : idRole.getOrDefault(ed.fromTaskId(), "id" + ed.fromTaskId() + "?");
          String to = idRole.getOrDefault(ed.toTaskId(), "id" + ed.toTaskId() + "?");
          edgeHist.merge(from + " -" + ed.kind() + "-> " + to, 1, Integer::sum);
        }
        // samples: recorded activeCount vs truth runnable count at sample time
        StringBuilder sj = new StringBuilder();
        for (Sample s : samples) {
          String role = idRole.getOrDefault(s.taskId(), s.taskId() == 0 ? "taskId0" : "id" + s.taskId() + "?");
          int truthRunnable = 0;
          for (Map<String, String> tk : t.tasks) {
            long a = ep(Long.parseLong(tk.get("startNs"))), b = ep(Long.parseLong(tk.get("endNs")));
            if (s.timeNs() >= a && s.timeNs() < b) truthRunnable++;
          }
          boolean rootRunning;
          if (sc.equals("S4")) {
            rootRunning = (s.timeNs() >= rs && s.timeNs() < ep(t.l("rootBlockStartNs")))
                || (s.timeNs() >= ep(t.l("rootTailStartNs")) && s.timeNs() < re);
          } else {
            rootRunning = false; // async roots return right after submitting (< 1 ms)
          }
          if (rootRunning) truthRunnable++;
          String work = vt ? work(s) : "";
          if (vt) truthRunnable = vtRunnable(t, s.timeNs(), rs, re);
          String key = s.kind() + " " + role + (sc.equals("S4") && role.equals("root")
              ? (s.timeNs() < ep(t.l("rootBlockEndNs")) ? "[blocked in join]" : "[tail spin]") : "")
              + " activeCount=" + s.activeCount() + " truthRunnable=" + truthRunnable;
          if (vt) {
            key = s.kind() + " " + role + " work=" + (work.isEmpty() ? "-" : work) + " lrs=" + lrsTag(s, lrs)
                + " activeCount=" + s.activeCount() + " truthRunnable=" + truthRunnable;
          }
          acHist.merge(key, 1, Integer::sum);
          sj.append(String.format(Locale.ROOT, "{\"kind\":\"%s\",\"tMs\":%.3f,\"taskId\":%d,\"activeCount\":%d,\"truth\":%d,\"thread\":\"%s\",\"state\":\"%s\"},",
              s.kind(), ms(s.timeNs() - rs), s.taskId(), s.activeCount(), truthRunnable, s.threadName(), s.state()));
          if (vt) {
            sj.setLength(sj.length() - 2);
            sj.append(String.format(Locale.ROOT, ",\"work\":\"%s\",\"lrs\":\"%s\",\"threadId\":%d,\"stack\":\"%s\",\"trunc\":%b},", work, lrsTag(s, lrs),
                s.threadId(), stackHint(s), truncated(s)));
          }
        }
        StringBuilder ej = new StringBuilder();
        for (LogicalEdge ed : edges) {
          ej.append(String.format(Locale.ROOT, "{\"from\":%d,\"to\":%d,\"kind\":\"%s\",\"tMs\":%.3f},",
              ed.fromTaskId(), ed.toTaskId(), ed.kind(), ms(ed.timeNs() - rs)));
        }
        StringBuilder rj = new StringBuilder();
        for (TaskSegment s : segs) {
          rj.append(String.format(Locale.ROOT, "{\"taskId\":%d,\"type\":\"%s\",\"pool\":\"%s\",\"thread\":\"%s\",\"anchor\":%b,\"startMs\":%.3f,\"endMs\":%.3f,\"readyMs\":%s},",
              s.taskId(), s.taskType(), s.poolId(), s.threadName(), s.isAnchor(), ms(s.startNs() - rs), ms(s.endNs() - rs),
              s.hasReady() ? f(ms(s.readyNs() - rs)) : "null"));
        }
        if (!firstJson) json.append(',');
        firstJson = false;
        json.append(String.format(Locale.ROOT,
            "{\"scenario\":\"%s\",\"index\":%s,\"localRootSpanId\":\"%d\",\"truthRootMs\":%.3f,\"rootThread\":\"%s\",\"blockStartMs\":%s,\"blockEndMs\":%s,\"tailStartMs\":%s,\"tailEndMs\":%s,"
                + "\"truthTasks\":[%s],\"segments\":[%s],\"edges\":[%s],\"samples\":[%s]}",
            sc, t.req.get("index"), lrs, ms(re - rs), t.req.get("rootThread"),
            sc.equals("S4") || vt && t.l("rootBlockStartNs") != 0 ? f(ms(ep(t.l("rootBlockStartNs")) - rs)) : "null",
            sc.equals("S4") || vt && t.l("rootBlockStartNs") != 0 ? f(ms(ep(t.l("rootBlockEndNs")) - rs)) : "null",
            sc.equals("S4") || vt && t.l("rootTailStartNs") != 0 ? f(ms(ep(t.l("rootTailStartNs")) - rs)) : "null",
            sc.equals("S4") || vt && t.l("rootTailStartNs") != 0 ? f(ms(ep(t.l("rootTailEndNs")) - rs)) : "null",
            strip(tj), strip(rj), strip(ej), strip(sj)));
      }
      out.append("=== ").append(sc).append(" : ").append(reqs.size()).append(" requests in phase, ")
          .append(nCovered).append(" started inside a recorded chunk; with any CPA event ").append(nAny)
          .append(", with root ANCHOR ").append(nAnchor).append('\n');
      out.append("  root wall truth (ms): ").append(stats(rootTruthDur)).append('\n');
      out.append("  root ANCHOR duration (ms): ").append(stats(anchorDur)).append('\n');
      out.append("  ANCHOR duration - truth (ms): ").append(stats(rootDurErr)).append('\n');
      out.append("  ANCHOR start - truth start (ms, includes clock mapping error): ").append(stats(rootStartErr)).append('\n');
      out.append("  root active segments sum (ms): ").append(stats(rootActive)).append('\n');
      out.append("  events per trace: ").append(segCountHist).append('\n');
      for (var r : roles.entrySet()) {
        RoleStats x = r.getValue();
        out.append("  task ").append(r.getKey()).append(": found ").append(x.found).append('/').append(x.n)
            .append("; duration err ").append(stats(x.durErr)).append("; start err ").append(stats(x.startErr))
            .append("; READY_KNOWN ").append(x.readyKnown).append("; recorded queue(start-ready) ").append(stats(x.recQueue))
            .append("; truth start-submit ").append(stats(x.truthQueueFromSubmit))
            .append("; poolId ").append(x.pools).append("; thread match ").append(x.threadMatch).append('\n');
      }
      out.append("  edges (role -KIND-> role : count over traces):\n");
      edgeHist.forEach((k, v) -> out.append("    ").append(k).append(" : ").append(v).append('\n'));
      out.append("  samples joined by localRootSpanId (kind role activeCount truthRunnable : count):\n");
      acHist.forEach((k, v) -> out.append("    ").append(k).append(" : ").append(v).append('\n'));
      out.append('\n');
    }
    if (anyVt) {
      // VT runs only: JDK version for the JDK-dependent checks and the JFR VT event counts
      json.append("],\"java\":\"").append(meta.get("java")).append("\",\"cpus\":").append(meta.get("cpus"))
          .append(",\"vtParallelism\":\"").append(meta.getOrDefault("vtParallelism", "default"))
          .append("\",\"vtEvents\":{");
      String sep = "";
      for (var ec : d.eventCounts.entrySet()) {
        if (ec.getKey().startsWith("jdk.VirtualThread")) {
          json.append(sep).append('"').append(ec.getKey()).append("\":").append(ec.getValue());
          sep = ",";
        }
      }
      json.append("}}");
    } else {
      json.append("]}");
    }
    Files.writeString(run.resolve("check.txt"), out);
    Files.writeString(run.resolve("check.json"), json);
    System.out.print(out);
  }

  static boolean isVt(String sc) {
    return sc.equals("S5") || sc.equals("S6") || sc.equals("S7") || sc.equals("S8");
  }

  static final Pattern WORK = Pattern.compile("gt\\.GroundTruth\\$(S[5-8][A-Za-z]+\\d+)\\.");

  /** The VT-scenario work class (or rootTail) whose frame is on the stack, "" when none. */
  static String work(Sample s) {
    for (String fr : s.frames()) {
      if (fr.equals("gt.GroundTruth.s8RootTail")) return "rootTail";
      Matcher m = WORK.matcher(fr);
      if (m.find()) return m.group(1);
    }
    return "";
  }

  /**
   * VT tasks: one summary per recorded task of the class (first segment's ready, first start, last end), the
   * task with the most active time first. A VT can carry several tasks of the same class (FutureTask and VT
   * constructor forks); the one that ran the code is the one with the active time.
   */
  static List<TaskSegment> vtTasks(List<TaskSegment> segs) {
    Map<Integer, List<TaskSegment>> by = segs.stream().filter(x -> !x.isAnchor())
        .collect(Collectors.groupingBy(TaskSegment::taskId, LinkedHashMap::new, Collectors.toList()));
    List<TaskSegment> out = new ArrayList<>();
    Map<Integer, Long> active = new HashMap<>();
    for (var e : by.entrySet()) {
      List<TaskSegment> l = new ArrayList<>(e.getValue());
      l.sort(Comparator.comparingLong(TaskSegment::startNs));
      TaskSegment a = l.get(0);
      long end = l.stream().mapToLong(TaskSegment::endNs).max().getAsLong();
      active.put(a.taskId(), l.stream().mapToLong(x -> x.endNs() - x.startNs()).sum());
      out.add(new TaskSegment(a.localRootSpanId(), a.spanId(), a.taskId(), a.taskType(), a.poolId(), a.readyNs(), a.startNs(),
          end, a.threadId(), a.threadName(), a.chunk(), a.flags()));
    }
    out.sort(Comparator.comparingLong((TaskSegment x) -> -active.get(x.taskId())).thenComparingLong(TaskSegment::startNs));
    return out;
  }

  /** A VT stack cut at the continuation return barrier: ends in "JVM Continuation" without VirtualThread.run. */
  static boolean truncated(Sample s) {
    List<String> f = s.frames();
    return !f.isEmpty() && f.get(f.size() - 1).equals("JVM Continuation") && !f.contains("java.lang.VirtualThread.run");
  }

  /** Leaf-most three frames, shortened, for the timeline tooltips. */
  static String stackHint(Sample s) {
    return s.frames().stream().limit(3).map(f -> f.replace("gt.GroundTruth$", "").replace("java.lang.", ""))
        .collect(Collectors.joining(" < ")).replace("\"", "'");
  }

  static String lrsTag(Sample s, long lrs) {
    return s.localRootSpanId() == lrs ? "R" : s.localRootSpanId() == 0 ? "0" : "other";
  }

  /** Samples joined by localRootSpanId plus any sample in the request window whose stack runs this run's work code. */
  static List<Sample> vtSamples(List<Sample> joined, List<Sample> byTime, long[] times, long from, long to) {
    Set<Sample> set = Collections.newSetFromMap(new IdentityHashMap<>());
    set.addAll(joined);
    int i = Arrays.binarySearch(times, from);
    if (i < 0) i = -i - 1;
    while (i > 0 && times[i - 1] >= from) i--;
    for (; i < times.length && times[i] < to; i++) {
      Sample s = byTime.get(i);
      if (!work(s).isEmpty()) set.add(s);
    }
    List<Sample> out = new ArrayList<>(set);
    out.sort(Comparator.comparingLong(Sample::timeNs));
    return out;
  }

  /** Truth runnable count for VT scenarios: tasks inside a spin phase, plus the root outside its block. */
  static int vtRunnable(Truth t, long tNs, long rs, long re) {
    int n = 0;
    for (Map<String, String> ph : t.phases) {
      if (ph.get("kind").equals("spin") && tNs >= ep(Long.parseLong(ph.get("startNs"))) && tNs < ep(Long.parseLong(ph.get("endNs")))) n++;
    }
    long bs = t.l("rootBlockStartNs");
    if (bs != 0) {
      if (tNs >= rs && tNs < ep(bs)) n++;
      long ts = t.l("rootTailStartNs");
      if (ts != 0 && tNs >= ep(ts) && tNs < re) n++;
    }
    return n;
  }

  /** Appends vthread and the phases of one VT truth task to its JSON object (replacing the closing brace). */
  static void vtTaskJson(StringBuilder tj, Truth t, Map<String, String> tk, long rs, String matchedBy) {
    tj.setLength(tj.length() - 2);
    String cls = tk.get("taskClass");
    tj.append(",\"cls\":\"").append(cls.substring(cls.lastIndexOf('$') + 1)).append("\",\"matchedBy\":\"").append(matchedBy)
        .append("\",\"vthread\":\"").append(tk.getOrDefault("vthread", "")).append("\",\"phases\":[");
    String sep = "";
    for (Map<String, String> ph : t.phases) {
      if (!ph.get("role").equals(tk.get("role"))) continue;
      tj.append(sep).append(String.format(Locale.ROOT,
          "{\"kind\":\"%s\",\"startMs\":%.3f,\"endMs\":%.3f,\"carrier\":\"%s\",\"carrierAfter\":\"%s\"}",
          ph.get("kind"), ms(ep(Long.parseLong(ph.get("startNs"))) - rs), ms(ep(Long.parseLong(ph.get("endNs"))) - rs),
          ph.get("carrier"), ph.get("carrierAfter")));
      sep = ",";
    }
    tj.append("]},");
  }

  static String strip(StringBuilder sb) {
    if (sb.length() > 0 && sb.charAt(sb.length() - 1) == ',') sb.setLength(sb.length() - 1);
    return sb.toString();
  }

  static final class RoleStats {
    int n, found, readyKnown, threadMatch;
    List<Double> durErr = new ArrayList<>(), startErr = new ArrayList<>(), recQueue = new ArrayList<>(),
        truthQueueFromSubmit = new ArrayList<>();
    Map<String, Integer> pools = new TreeMap<>();
  }
}
