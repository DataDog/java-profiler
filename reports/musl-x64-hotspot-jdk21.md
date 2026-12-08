---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 13:50:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 67 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 12 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 67-86 cores)</summary>

```
1796755508 67
1796755513 67
1796755518 67
1796755523 67
1796755528 74
1796755533 74
1796755538 74
1796755543 74
1796755548 74
1796755553 74
1796755558 74
1796755563 79
1796755568 79
1796755573 79
1796755578 79
1796755583 79
1796755588 79
1796755593 79
1796755598 79
1796755603 86
```
</details>

---

