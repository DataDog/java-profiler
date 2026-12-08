---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 10:30:06 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 42 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1261 |
| Sample Rate | 21.02/sec |
| Health Score | 1314% |
| Threads | 14 |
| Allocations | 747 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1365 |
| Sample Rate | 22.75/sec |
| Health Score | 1422% |
| Threads | 17 |
| Allocations | 842 |

<details>
<summary>CPU Timeline (2 unique values: 42-47 cores)</summary>

```
1796743576 42
1796743581 42
1796743586 42
1796743591 42
1796743596 42
1796743601 47
1796743606 47
1796743611 47
1796743616 47
1796743621 47
1796743626 47
1796743631 47
1796743636 47
1796743641 47
1796743646 47
1796743651 47
1796743656 47
1796743661 47
1796743666 47
1796743671 47
```
</details>

---

