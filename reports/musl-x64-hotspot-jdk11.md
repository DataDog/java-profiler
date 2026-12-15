---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 05:54:01 EST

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
| CPU Cores (start) | 89 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 12 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 9 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (5 unique values: 75-94 cores)</summary>

```
1797331801 89
1797331806 94
1797331811 94
1797331816 85
1797331821 85
1797331826 85
1797331831 85
1797331836 85
1797331841 85
1797331846 85
1797331851 77
1797331856 77
1797331861 77
1797331866 77
1797331871 77
1797331876 77
1797331881 75
1797331886 75
1797331891 75
1797331896 75
```
</details>

---

