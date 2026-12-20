---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-20 00:04:43 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797742829 30
1797742834 30
1797742839 30
1797742844 30
1797742849 30
1797742854 30
1797742859 30
1797742864 30
1797742869 30
1797742874 30
1797742879 30
1797742884 30
1797742889 30
1797742894 30
1797742899 30
1797742904 30
1797742909 30
1797742914 30
1797742919 30
1797742924 30
```
</details>

---

