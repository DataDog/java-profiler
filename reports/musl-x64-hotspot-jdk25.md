---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 14:41:37 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 68 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 70 |
| Sample Rate | 1.17/sec |
| Health Score | 73% |
| Threads | 9 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 7 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (5 unique values: 61-77 cores)</summary>

```
1797449819 61
1797449824 61
1797449829 61
1797449834 61
1797449839 61
1797449844 61
1797449849 61
1797449854 61
1797449859 61
1797449864 61
1797449869 70
1797449874 70
1797449879 70
1797449884 70
1797449889 70
1797449894 70
1797449899 70
1797449904 70
1797449909 72
1797449914 72
```
</details>

---

