---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 12:30:48 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1429 |
| Sample Rate | 23.82/sec |
| Health Score | 1489% |
| Threads | 14 |
| Allocations | 791 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1528 |
| Sample Rate | 25.47/sec |
| Health Score | 1592% |
| Threads | 16 |
| Allocations | 901 |

<details>
<summary>CPU Timeline (4 unique values: 53-59 cores)</summary>

```
1796750742 59
1796750747 59
1796750752 59
1796750757 53
1796750762 53
1796750767 53
1796750772 53
1796750777 53
1796750782 53
1796750787 53
1796750792 55
1796750797 55
1796750802 55
1796750807 55
1796750812 55
1796750817 55
1796750822 55
1796750827 55
1796750832 55
1796750837 57
```
</details>

---

