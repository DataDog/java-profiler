// Copyright 2026, Datadog, Inc.
import java.io.File;
import java.util.*;
import org.openjdk.jmc.common.item.*;
import org.openjdk.jmc.common.unit.*;
import org.openjdk.jmc.flightrecorder.JfrLoaderToolkit;

/**
 * One line per local root span: event counts, the root ANCHOR (flags, start, ready, end in epoch ns) and
 * the summary tasks ({@code id|type|startNs|durNs}). Usage: TruncDump file.jfr...
 */
public class TruncDump {
  static final class T {
    long segs, edges, forks, flags = -1, aStart, aReady, aEnd, maxTask;
    final List<String> summaries = new ArrayList<>();
    final Set<Long> ids = new TreeSet<>();
  }

  public static void main(String[] a) throws Exception {
    Map<Long, T> traces = new TreeMap<>();
    for (String f : a) {
      IItemCollection items = JfrLoaderToolkit.loadEvents(new File(f));
      for (IItemIterable it : items.apply(ItemFilters.type("datadog.LogicalTask"))) {
        IType<IItem> t = it.getType();
        var lrs = acc(t, "localRootSpanId");
        var task = acc(t, "taskId");
        var flags = acc(t, "flags");
        var st = acc(t, "startTime");
        var du = acc(t, "duration");
        var rd = acc(t, "readyTime");
        var ty = acc(t, "taskType");
        for (IItem i : it) {
          T x = traces.computeIfAbsent(((Number) lrs.getMember(i)).longValue(), k -> new T());
          long fl = ((Number) flags.getMember(i)).longValue();
          long id = ((Number) task.getMember(i)).longValue();
          long s = ns(st.getMember(i), true);
          long d = ns(du.getMember(i), false);
          x.maxTask = Math.max(x.maxTask, id);
          x.ids.add(id);
          if ((fl & 1) != 0) {
            x.flags = fl;
            x.aStart = s;
            x.aEnd = s + d;
            x.aReady = ns(rd.getMember(i), true);
          } else {
            x.segs++;
            String type = String.valueOf(ty.getMember(i));
            if (type.startsWith("summary:")) {
              x.summaries.add(id + "|" + type + "|" + s + "|" + d);
            }
          }
        }
      }
      for (IItemIterable it : items.apply(ItemFilters.type("datadog.LogicalEdge"))) {
        var lrs = acc(it.getType(), "localRootSpanId");
        var kind = acc(it.getType(), "kind");
        for (IItem i : it) {
          T x = traces.computeIfAbsent(((Number) lrs.getMember(i)).longValue(), k -> new T());
          x.edges++;
          if (((Number) kind.getMember(i)).longValue() == 1) {
            x.forks++;
          }
        }
      }
    }
    for (var e : traces.entrySet()) {
      T x = e.getValue();
      System.out.println("TRACE\t" + e.getKey() + "\t" + x.segs + "\t" + x.edges + "\t" + x.forks + "\t" + x.flags + "\t"
          + x.aStart + "\t" + x.aReady + "\t" + x.aEnd + "\t" + x.maxTask + "\t" + x.ids.size() + "\t"
          + String.join(";", x.summaries));
    }
  }

  static long ns(Object q, boolean epoch) {
    IQuantity x = (IQuantity) q;
    return epoch ? x.clampedLongValueIn(UnitLookup.EPOCH_NS) : x.clampedLongValueIn(UnitLookup.NANOSECOND);
  }

  static IMemberAccessor<?, IItem> acc(IType<IItem> t, String id) {
    for (var e : t.getAccessorKeys().entrySet()) {
      if (e.getKey().getIdentifier().equals(id)) {
        return t.getAccessor(e.getKey());
      }
    }
    throw new RuntimeException("no field " + id);
  }
}
