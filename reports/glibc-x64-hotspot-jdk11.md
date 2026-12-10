---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 10:52:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 57 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 144 |
| Sample Rate | 2.40/sec |
| Health Score | 150% |
| Threads | 9 |
| Allocations | 51 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 11 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 57-71 cores)</summary>

```
1796917716 57
1796917721 57
1796917726 57
1796917731 57
1796917736 57
1796917741 57
1796917746 57
1796917751 57
1796917756 71
1796917761 71
1796917766 71
1796917771 71
1796917776 71
1796917781 71
1796917786 71
1796917791 69
1796917796 69
1796917801 69
1796917806 69
1796917811 69
```
</details>

---

