---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 09:45:32 EST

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
| CPU Cores (start) | 77 |
| CPU Cores (end) | 65 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 141 |
| Sample Rate | 2.35/sec |
| Health Score | 147% |
| Threads | 12 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 8 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (6 unique values: 64-77 cores)</summary>

```
1796740829 77
1796740834 77
1796740839 77
1796740844 77
1796740849 77
1796740854 75
1796740859 75
1796740864 75
1796740869 64
1796740874 64
1796740879 67
1796740884 67
1796740889 67
1796740894 67
1796740899 67
1796740904 67
1796740909 76
1796740914 76
1796740919 76
1796740924 65
```
</details>

---

