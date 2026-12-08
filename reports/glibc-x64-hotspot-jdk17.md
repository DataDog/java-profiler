---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 10:30:07 EST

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
| CPU Cores (start) | 38 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1090 |
| Sample Rate | 18.17/sec |
| Health Score | 1136% |
| Threads | 12 |
| Allocations | 790 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1267 |
| Sample Rate | 21.12/sec |
| Health Score | 1320% |
| Threads | 15 |
| Allocations | 898 |

<details>
<summary>CPU Timeline (2 unique values: 30-38 cores)</summary>

```
1796743551 38
1796743556 38
1796743561 38
1796743566 38
1796743571 38
1796743576 38
1796743581 38
1796743586 38
1796743591 38
1796743596 38
1796743601 38
1796743606 38
1796743611 38
1796743616 38
1796743621 38
1796743626 30
1796743631 30
1796743636 30
1796743641 30
1796743646 30
```
</details>

---

