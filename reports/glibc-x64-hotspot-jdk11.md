---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 13:13:53 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 82 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 11 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 6 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (6 unique values: 49-82 cores)</summary>

```
1796839637 82
1796839642 53
1796839647 53
1796839652 53
1796839657 53
1796839662 49
1796839667 49
1796839672 49
1796839677 49
1796839682 51
1796839687 51
1796839692 51
1796839697 53
1796839702 53
1796839707 58
1796839712 58
1796839717 67
1796839722 67
1796839727 67
1796839732 67
```
</details>

---

