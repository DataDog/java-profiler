// Copyright 2026, Datadog, Inc.

package com.datadoghq.profiler;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.io.ByteArrayOutputStream;
import java.lang.reflect.Method;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

/**
 * dd-trace-java uploads a JDK JFR chunk followed by the profiler's chunk. {@code jdk.jfr} parses
 * such a file with the first chunk's pools (one per type id) and tick base, so the profiler's chunk
 * must not reuse the first chunk's type ids and must count ticks on the JVM's JFR clock.
 */
public class JfrChunkAppendCompatibilityTest extends AbstractProfilerTest {
  private static final String FOREIGN_EVENT = "test.PoolRefEvent";
  // Ids of the first chunk of a JDK 8 recording: java.lang.Class is 20, java.lang.String 21.
  private static final int ID_LONG = 11;
  private static final int ID_CLASS = 20;
  private static final int ID_STRING = 21;
  private static final int ID_TIMESTAMP = 22;
  private static final int ID_EVENT = 100;
  private static final long CLASS_KEY = 7;

  @Override
  protected String getProfilerCommand() {
    return "cpu=1ms";
  }

  @Test
  public void profilerChunkAfterAJdk8NumberedChunkParses() throws Exception {
    Assumptions.assumeTrue(Platform.isJavaVersionAtLeast(11));
    Assumptions.assumeFalse(Platform.isJ9());
    spin();
    // An endpoint label makes the chunk carry a java.lang.String pool, the first pool to hit
    // JDK 8's java.lang.Class id.
    assertTrue(profiler.recordTraceRoot(1, "GET /append", 100));
    stopProfiler();

    Path combined = Files.createTempFile("jfr-append", ".jfr");
    try {
      ByteArrayOutputStream out = new ByteArrayOutputStream();
      out.write(jdk8NumberedChunk());
      out.write(Files.readAllBytes(jfrDump));
      Files.write(combined, out.toByteArray());

      int foreign = 0;
      int profiler = 0;
      Class<?> fileClass = Class.forName("jdk.jfr.consumer.RecordingFile");
      Object file = fileClass.getConstructor(Path.class).newInstance(combined);
      try {
        Method hasMore = fileClass.getMethod("hasMoreEvents");
        Method read = fileClass.getMethod("readEvent");
        while ((Boolean) hasMore.invoke(file)) {
          Object event = read.invoke(file);
          Object type = event.getClass().getMethod("getEventType").invoke(event);
          String name = (String) type.getClass().getMethod("getName").invoke(type);
          if (name.equals(FOREIGN_EVENT)) {
            foreign++;
          } else if (name.startsWith("datadog.")) {
            profiler++;
          }
        }
      } finally {
        fileClass.getMethod("close").invoke(file);
      }
      assertEquals(1, foreign, "the first chunk's event is read");
      assertTrue(profiler > 0, "the profiler chunk's events are read");
    } finally {
      Files.deleteIfExists(combined);
    }
  }

  @Test
  public void profilerTicksConvertWithTheJdkChunkTimeBase() throws Exception {
    Assumptions.assumeTrue(Platform.isJavaVersionAtLeast(11));
    Assumptions.assumeFalse(Platform.isJ9());
    Class<?> recordingClass = Class.forName("jdk.jfr.Recording");
    Object recording = recordingClass.getConstructor().newInstance();
    Path jdkDump = Files.createTempFile("jdk-chunk", ".jfr");
    try {
      recordingClass.getMethod("start").invoke(recording);
      spin();
      long ticks = profiler.getCurrentTicks();
      long wallMillis = System.currentTimeMillis();
      recordingClass.getMethod("dump", Path.class).invoke(recording, jdkDump);

      // Chunk header: start time (ns) at 32, start ticks at 48, ticks per second at 56.
      ByteBuffer header = ByteBuffer.wrap(Files.readAllBytes(jdkDump), 0, 64);
      long startNanos = header.getLong(32);
      long startTicks = header.getLong(48);
      long ticksPerSecond = header.getLong(56);
      assertTrue(ticksPerSecond > 0, "the JDK chunk header carries the tick frequency");
      double epochMillis =
          startNanos / 1e6 + (double) (ticks - startTicks) * 1e3 / (double) ticksPerSecond;
      assertEquals(
          wallMillis,
          epochMillis,
          10_000,
          "profiler ticks converted with the JDK chunk header must give the wall time");
    } finally {
      recordingClass.getMethod("close").invoke(recording);
      Files.deleteIfExists(jdkDump);
    }
  }

  private static void spin() {
    long end = System.nanoTime() + 300_000_000L;
    long sink = 0;
    while (System.nanoTime() < end) {
      sink += System.identityHashCode(new Object());
    }
    if (sink == 42) {
      System.out.print("");
    }
  }

  /** A chunk with one event referencing a pooled {@code java.lang.Class} numbered as in JDK 8. */
  private static byte[] jdk8NumberedChunk() {
    List<String> strings = new ArrayList<>();
    ByteArrayOutputStream types = new ByteArrayOutputStream();
    int typeCount = 0;
    typeCount += writeType(types, strings, "long", ID_LONG, null);
    typeCount += writeType(types, strings, "java.lang.String", ID_STRING, null);
    typeCount +=
        writeType(types, strings, "java.lang.Class", ID_CLASS, new int[][] {{0, ID_STRING, 0}});
    typeCount +=
        writeType(
            types, strings, "jdk.jfr.Timestamp", ID_TIMESTAMP, new int[][] {{1, ID_STRING, 0}});
    typeCount += writeEventType(types, strings);

    // root > metadata > types, then root > region
    List<byte[]> rootChildren = new ArrayList<>();
    rootChildren.add(element(strings, "metadata", new String[0], typeCount, types.toByteArray()));
    rootChildren.add(
        element(strings, "region", new String[] {"locale", "en_US", "gmtOffset", "0"}, 0, null));
    ByteArrayOutputStream root = new ByteArrayOutputStream();
    putVar(root, intern(strings, "root"));
    putVar(root, 0);
    putVar(root, rootChildren.size());
    for (byte[] child : rootChildren) {
      root.write(child, 0, child.length);
    }

    ByteArrayOutputStream body = new ByteArrayOutputStream();
    putVar(body, strings.size());
    for (String s : strings) {
      body.write(3);
      byte[] utf8 = s.getBytes(StandardCharsets.UTF_8);
      putVar(body, utf8.length);
      body.write(utf8, 0, utf8.length);
    }
    body.write(root.toByteArray(), 0, root.size());

    ByteArrayOutputStream metadataEvent = new ByteArrayOutputStream();
    putVar(metadataEvent, 0); // type id: metadata
    putVar(metadataEvent, 1); // start
    putVar(metadataEvent, 0); // duration
    putVar(metadataEvent, 987_654_321L); // metadata id, distinct from the profiler chunk's
    metadataEvent.write(body.toByteArray(), 0, body.size());
    byte[] metadataBytes = sized(metadataEvent.toByteArray());

    ByteArrayOutputStream ev = new ByteArrayOutputStream();
    putVar(ev, ID_EVENT);
    putVar(ev, 1000); // startTime ticks
    putVar(ev, CLASS_KEY);
    byte[] eventBytes = sized(ev.toByteArray());

    ByteArrayOutputStream cp = new ByteArrayOutputStream();
    putVar(cp, 1); // checkpoint type id
    putVar(cp, 1000); // start
    putVar(cp, 0); // duration
    putVar(cp, 0); // delta to the next checkpoint: none
    cp.write(0); // flush flag
    putVar(cp, 1); // pool count
    putVar(cp, ID_CLASS);
    putVar(cp, 1); // entries
    putVar(cp, CLASS_KEY);
    cp.write(3); // name: UTF-8 string
    cp.write(1);
    cp.write('C');
    byte[] cpBytes = sized(cp.toByteArray());

    int headerSize = 68;
    int cpPos = headerSize + eventBytes.length;
    int metaPos = cpPos + cpBytes.length;
    int size = metaPos + metadataBytes.length;
    ByteBuffer chunk = ByteBuffer.allocate(size);
    chunk.put(new byte[] {'F', 'L', 'R', 0});
    chunk.putShort((short) 2).putShort((short) 0);
    chunk.putLong(size).putLong(cpPos).putLong(metaPos);
    chunk.putLong(1_000_000_000L).putLong(1_000_000L).putLong(1000).putLong(1_000_000_000L);
    chunk.putInt(1);
    chunk.put(eventBytes).put(cpBytes).put(metadataBytes);
    return chunk.array();
  }

  /** Prefixes the event with its size, which counts the size field itself. */
  private static byte[] sized(byte[] payload) {
    ByteArrayOutputStream out = new ByteArrayOutputStream();
    int size = payload.length + 1;
    if (size >= 0x80) {
      size += 1;
    }
    putVar(out, size);
    out.write(payload, 0, payload.length);
    return out.toByteArray();
  }

  private static int writeType(
      ByteArrayOutputStream out,
      List<String> strings,
      String name,
      int id,
      int[][] fields /* {name index marker, class id, constantPool} */) {
    String[] attrs = new String[] {"name", name, "id", String.valueOf(id)};
    ByteArrayOutputStream kids = new ByteArrayOutputStream();
    int count = 0;
    if (fields != null) {
      for (int[] f : fields) {
        String fieldName = f[0] == 0 ? "name" : "value";
        byte[] field =
            element(
                strings,
                "field",
                new String[] {"name", fieldName, "class", String.valueOf(f[1])},
                0,
                null);
        kids.write(field, 0, field.length);
        count++;
      }
    }
    byte[] type = element(strings, "class", attrs, count, kids.toByteArray());
    out.write(type, 0, type.length);
    return 1;
  }

  private static int writeEventType(ByteArrayOutputStream out, List<String> strings) {
    byte[] annotation =
        element(
            strings,
            "annotation",
            new String[] {"class", String.valueOf(ID_TIMESTAMP), "value", "TICKS"},
            0,
            null);
    byte[] startTime =
        element(
            strings,
            "field",
            new String[] {"name", "startTime", "class", String.valueOf(ID_LONG)},
            1,
            annotation);
    byte[] pooled =
        element(
            strings,
            "field",
            new String[] {"name", "cls", "class", String.valueOf(ID_CLASS), "constantPool", "true"},
            0,
            null);
    ByteArrayOutputStream kids = new ByteArrayOutputStream();
    kids.write(startTime, 0, startTime.length);
    kids.write(pooled, 0, pooled.length);
    byte[] type =
        element(
            strings,
            "class",
            new String[] {
              "name", FOREIGN_EVENT, "id", String.valueOf(ID_EVENT), "superType", "jdk.jfr.Event"
            },
            2,
            kids.toByteArray());
    out.write(type, 0, type.length);
    return 1;
  }

  private static byte[] element(
      List<String> strings, String name, String[] attrs, int childCount, byte[] children) {
    ByteArrayOutputStream out = new ByteArrayOutputStream();
    putVar(out, intern(strings, name));
    putVar(out, attrs.length / 2);
    for (String a : attrs) {
      putVar(out, intern(strings, a));
    }
    putVar(out, childCount);
    if (children != null) {
      out.write(children, 0, children.length);
    }
    return out.toByteArray();
  }

  private static int intern(List<String> strings, String s) {
    int i = strings.indexOf(s);
    if (i < 0) {
      strings.add(s);
      i = strings.size() - 1;
    }
    return i;
  }

  /** JFR's compressed long: 7 bits per byte, least significant group first. */
  private static void putVar(ByteArrayOutputStream out, long v) {
    while ((v & ~0x7FL) != 0) {
      out.write((int) ((v & 0x7F) | 0x80));
      v >>>= 7;
    }
    out.write((int) v);
  }
}
