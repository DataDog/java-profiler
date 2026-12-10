---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 05:49:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 48 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 143 |
| Sample Rate | 2.38/sec |
| Health Score | 149% |
| Threads | 11 |
| Allocations | 83 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 8 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 42-75 cores)</summary>

```
1796899493 48
1796899498 48
1796899503 48
1796899508 48
1796899513 48
1796899518 48
1796899523 48
1796899528 48
1796899533 48
1796899538 48
1796899543 48
1796899548 48
1796899553 48
1796899558 48
1796899563 75
1796899568 75
1796899573 75
1796899578 75
1796899583 75
1796899588 75
```
</details>

---

