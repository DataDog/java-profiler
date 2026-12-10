---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 07:47:44 EST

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
| CPU Cores (start) | 56 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 10 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 56-64 cores)</summary>

```
1796906642 56
1796906647 56
1796906652 56
1796906657 56
1796906662 64
1796906667 64
1796906672 64
1796906677 64
1796906682 64
1796906687 64
1796906692 64
1796906697 64
1796906702 64
1796906707 64
1796906712 59
1796906718 59
1796906723 59
1796906728 59
1796906733 59
1796906738 59
```
</details>

---

