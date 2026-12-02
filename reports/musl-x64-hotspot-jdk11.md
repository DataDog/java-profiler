---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-02 05:53:10 EST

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
| CPU Cores (start) | 74 |
| CPU Cores (end) | 92 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 151 |
| Sample Rate | 2.52/sec |
| Health Score | 158% |
| Threads | 11 |
| Allocations | 48 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 6 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 74-92 cores)</summary>

```
1796208529 74
1796208534 74
1796208539 74
1796208544 83
1796208549 83
1796208554 83
1796208559 83
1796208564 83
1796208569 83
1796208574 83
1796208579 83
1796208584 92
1796208589 92
1796208594 92
1796208599 92
1796208604 92
1796208609 92
1796208614 92
1796208619 92
1796208624 92
```
</details>

---

