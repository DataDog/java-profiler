---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 10:30:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 40 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1224 |
| Sample Rate | 20.40/sec |
| Health Score | 1275% |
| Threads | 15 |
| Allocations | 706 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1435 |
| Sample Rate | 23.92/sec |
| Health Score | 1495% |
| Threads | 18 |
| Allocations | 786 |

<details>
<summary>CPU Timeline (2 unique values: 28-40 cores)</summary>

```
1796743536 40
1796743541 40
1796743546 40
1796743551 40
1796743556 40
1796743561 40
1796743566 40
1796743571 40
1796743576 40
1796743581 40
1796743586 40
1796743591 40
1796743596 40
1796743601 40
1796743606 40
1796743611 28
1796743616 28
1796743621 28
1796743626 28
1796743631 28
```
</details>

---

