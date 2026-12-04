// Copyright 2026, Datadog, Inc.
import java.io.File;
import java.util.*;
import org.openjdk.jmc.common.item.*;
import org.openjdk.jmc.flightrecorder.JfrLoaderToolkit;

/**
 * Prints every LogicalTask event of the summary tasks (a task id with at least one "summary:*" typed event), one line each:
 * SUM lrs taskId flags startEpochNs durationNs thread type. Also ANCH lrs startEpochNs endEpochNs for each root anchor.
 * Usage (JDK 22+, runs with TruncDump.java in the same directory): SumDump file.jfr...
 */
public class SumDump {
  record Ev(long lrs, long id, long flags, long start, long dur, String thread, String type) {}

  public static void main(String[] a) throws Exception {
    List<Ev> all = new ArrayList<>();
    for (String f : a) {
      IItemCollection items = JfrLoaderToolkit.loadEvents(new File(f));
      for (IItemIterable it : items.apply(ItemFilters.type("datadog.LogicalTask"))) {
        var t = it.getType();
        var lrs = TruncDump.acc(t, "localRootSpanId"); var task = TruncDump.acc(t, "taskId"); var fl = TruncDump.acc(t, "flags");
        var st = TruncDump.acc(t, "startTime"); var du = TruncDump.acc(t, "duration"); var ty = TruncDump.acc(t, "taskType");
        var th = TruncDump.acc(t, "eventThread");
        for (IItem i : it) {
          all.add(new Ev(((Number) lrs.getMember(i)).longValue(), ((Number) task.getMember(i)).longValue(),
              ((Number) fl.getMember(i)).longValue(), TruncDump.ns(st.getMember(i), true), TruncDump.ns(du.getMember(i), false),
              String.valueOf(th.getMember(i)), String.valueOf(ty.getMember(i))));
        }
      }
    }
    Set<String> sumIds = new HashSet<>();
    for (Ev e : all) {
      if (e.type().startsWith("summary:")) sumIds.add(e.lrs() + ":" + e.id());
    }
    all.sort(Comparator.comparingLong(Ev::start));
    for (Ev e : all) {
      if ((e.flags() & 1) != 0) {
        System.out.println("ANCH\t" + e.lrs() + "\t" + e.start() + "\t" + (e.start() + e.dur()));
      } else if (sumIds.contains(e.lrs() + ":" + e.id())) {
        System.out.println("SUM\t" + e.lrs() + "\t" + e.id() + "\t" + e.flags() + "\t" + e.start() + "\t" + e.dur() + "\t" + e.thread() + "\t" + e.type());
      }
    }
  }
}
