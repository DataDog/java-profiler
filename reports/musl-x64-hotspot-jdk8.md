---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-11 09:09:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 68 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 162 |
| Sample Rate | 2.70/sec |
| Health Score | 169% |
| Threads | 12 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 14 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (5 unique values: 65-71 cores)</summary>

```
1796997746 68
1796997751 68
1796997756 68
1796997761 65
1796997766 65
1796997771 65
1796997776 65
1796997781 65
1796997786 65
1796997791 65
1796997796 65
1796997801 71
1796997806 71
1796997811 71
1796997816 69
1796997821 69
1796997826 69
1796997831 69
1796997836 69
1796997841 66
```
</details>

---

