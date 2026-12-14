/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.referencechains;

import static com.datadoghq.profiler.referencechains.LeakTagCorrelationScenario.FOUND_MARKER;
import static com.datadoghq.profiler.referencechains.LeakTagCorrelationScenario.NO_LIVE_OBJECT_MARKER;
import static com.datadoghq.profiler.referencechains.ReferenceChainAssertions.LEAK_TAG_BASE;
import static org.junit.jupiter.api.Assertions.assertEquals;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.stream.Stream;
import org.junit.jupiter.api.Test;
import org.openjdk.jmc.common.IMCPackage;
import org.openjdk.jmc.common.IMCType;
import org.openjdk.jmc.common.item.Attribute;
import org.openjdk.jmc.common.item.IAccessorKey;
import org.openjdk.jmc.common.item.IAttribute;
import org.openjdk.jmc.common.item.ICanonicalAccessorFactory;
import org.openjdk.jmc.common.item.IItem;
import org.openjdk.jmc.common.item.IMemberAccessor;
import org.openjdk.jmc.common.item.IType;
import org.openjdk.jmc.common.item.ItemCollectionToolkit;
import org.openjdk.jmc.common.unit.UnitLookup;

/** Exercises the child scenario's scanner with synthetic events in a single dump. */
class LeakTagCorrelationScenarioScanTest {
  private static final EventType CHAIN =
      new EventType(
          "datadog.ReferenceChain",
          "chain",
          "targetTag",
          "depth",
          "rootKind",
          "leakTagIncarnation",
          "edges");
  private static final EventType LIVE_OBJECT =
      new EventType("datadog.HeapLiveObject", "objectClass", "leakTag", "leakTagIncarnation");
  private static final IMCType BYTE_ARRAY = new ClassName("byte[]");

  @Test
  void laterFixtureChainWinsOverAnEarlierChainWithAStaleIncarnation() {
    long firstTag = LEAK_TAG_BASE + 3;
    long secondTag = LEAK_TAG_BASE + 7;
    long incarnation = 3;
    IItem firstChain = chain(firstTag, incarnation);
    IItem staleLiveObject = LIVE_OBJECT.item(BYTE_ARRAY, firstTag, 1L);

    // Neither a recycled tag nor the same incarnation on another tag can satisfy the join.
    assertEquals(NO_LIVE_OBJECT_MARKER + firstTag, scan(firstChain, staleLiveObject));
    assertEquals(
        FOUND_MARKER + secondTag,
        scan(
            firstChain,
            chain(secondTag, incarnation),
            staleLiveObject,
            LIVE_OBJECT.item(BYTE_ARRAY, secondTag, incarnation)));
  }

  private static String scan(IItem... items) {
    return LeakTagCorrelationScenario.resultLine(
        LeakTagCorrelationScenario.scan(ItemCollectionToolkit.build(Stream.of(items)), false));
  }

  private static IItem chain(long tag, long incarnation) {
    return CHAIN.item(
        new IMCType[] {
          BYTE_ARRAY,
          new ClassName("java.lang.Object[]"),
          new ClassName("java.util.ArrayList"),
          new ClassName(LeakTagCorrelationScenario.class.getName())
        },
        tag,
        2,
        "static_field",
        incarnation,
        new String[] {"element", "elementData", "LEAK_SINK", "static_field"});
  }

  /** Provides JMC metadata and member access for rows in encounter order. */
  private static final class EventType implements IType<IItem> {
    private final String identifier;
    private final Map<IAccessorKey<?>, IAttribute<?>> attributes = new LinkedHashMap<>();

    EventType(String identifier, String... fields) {
      this.identifier = identifier;
      for (String field : fields) {
        IAttribute<?> attribute = Attribute.attr(field, field, UnitLookup.UNKNOWN);
        attributes.put(attribute.getKey(), attribute);
      }
    }

    IItem item(Object... values) {
      if (values.length != attributes.size()) {
        throw new IllegalArgumentException("Wrong field count for " + identifier);
      }
      return new Event(this, values);
    }

    @Override
    public String getIdentifier() {
      return identifier;
    }

    @Override
    public String getName() {
      return identifier;
    }

    @Override
    public String getDescription() {
      return identifier;
    }

    @Override
    public List<IAttribute<?>> getAttributes() {
      return new ArrayList<>(attributes.values());
    }

    @Override
    public Map<IAccessorKey<?>, IAttribute<?>> getAccessorKeys() {
      return attributes;
    }

    @Override
    public boolean hasAttribute(ICanonicalAccessorFactory<?> attribute) {
      return attributes.containsKey(attribute.getKey());
    }

    @Override
    @SuppressWarnings("unchecked")
    public <M> IMemberAccessor<M, IItem> getAccessor(IAccessorKey<M> key) {
      int index = new ArrayList<>(attributes.keySet()).indexOf(key);
      return index < 0 ? null : item -> (M) ((Event) item).values[index];
    }
  }

  private static final class Event implements IItem {
    private final EventType type;
    private final Object[] values;

    Event(EventType type, Object[] values) {
      this.type = type;
      this.values = values;
    }

    @Override
    public IType<?> getType() {
      return type;
    }
  }

  private static final class ClassName implements IMCType {
    private final String name;

    ClassName(String name) {
      this.name = name;
    }

    @Override
    public String getFullName() {
      return name;
    }

    @Override
    public String getTypeName() {
      return name.substring(name.lastIndexOf('.') + 1);
    }

    @Override
    public IMCPackage getPackage() {
      return null;
    }
  }
}
