---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 10:55:32 EST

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
| CPU Cores (start) | 88 |
| CPU Cores (end) | 81 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 166 |
| Sample Rate | 2.77/sec |
| Health Score | 173% |
| Threads | 13 |
| Allocations | 44 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 11 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (3 unique values: 79-88 cores)</summary>

```
1796917791 88
1796917796 88
1796917801 88
1796917806 88
1796917811 88
1796917816 88
1796917821 79
1796917826 79
1796917831 79
1796917836 79
1796917841 79
1796917846 79
1796917851 81
1796917856 81
1796917861 81
1796917866 81
1796917871 81
1796917876 81
1796917881 81
1796917886 81
```
</details>

---

