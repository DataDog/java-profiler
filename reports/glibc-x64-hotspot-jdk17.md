---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 00:06:36 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 26 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 11 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 10 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (3 unique values: 26-45 cores)</summary>

```
1796792539 26
1796792544 26
1796792549 26
1796792554 43
1796792559 43
1796792564 43
1796792569 43
1796792574 43
1796792579 43
1796792584 43
1796792589 43
1796792594 43
1796792599 43
1796792604 43
1796792609 43
1796792614 45
1796792619 45
1796792624 45
1796792629 45
1796792634 45
```
</details>

---

