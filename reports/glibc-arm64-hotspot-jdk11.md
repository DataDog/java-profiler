---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-28 00:04:33 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 20 |
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 42 |
| Sample Rate | 0.70/sec |
| Health Score | 44% |
| Threads | 11 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 20-25 cores)</summary>

```
1798434051 20
1798434056 20
1798434061 20
1798434066 20
1798434071 20
1798434076 20
1798434081 20
1798434086 20
1798434091 20
1798434096 20
1798434101 20
1798434106 20
1798434111 20
1798434116 20
1798434121 20
1798434126 20
1798434131 20
1798434136 20
1798434141 20
1798434146 20
```
</details>

---

