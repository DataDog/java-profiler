// Copyright 2026, Datadog, Inc.
import java.io.File;
import java.util.*;
import org.openjdk.jmc.common.item.*;
import org.openjdk.jmc.flightrecorder.JfrLoaderToolkit;

/** Prints the max value per datadog.ProfilerCounter name across the given JFR files (counters are cumulative). */
public class Counters {
  public static void main(String[] a) throws Exception {
    Map<String, Object> max = new TreeMap<>();
    for (String f : a) {
      IItemCollection items = JfrLoaderToolkit.loadEvents(new File(f));
      for (IItemIterable it : items.apply(ItemFilters.type("datadog.ProfilerCounter"))) {
        IType<IItem> t = it.getType();
        var acc = new ArrayList<IMemberAccessor<?, IItem>>();
        var keys = new ArrayList<String>();
        for (var e : t.getAccessorKeys().entrySet()) { keys.add(e.getKey().getIdentifier()); acc.add(t.getAccessor(e.getKey())); }
        for (IItem i : it) {
          StringBuilder sb = new StringBuilder(); String name = null; Object val = null;
          for (int k = 0; k < keys.size(); k++) {
            Object v = acc.get(k).getMember(i);
            if (keys.get(k).equals("name")) name = String.valueOf(v);
            if (keys.get(k).equals("count")) val = v;
          }
          if (name != null) max.merge(name, String.valueOf(val), (x, y) -> y);
        }
      }
    }
    max.forEach((k, v) -> System.out.println(k + " = " + v));
  }
}
