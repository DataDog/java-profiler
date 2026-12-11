---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 04:24:30 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 81 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 117 |
| Sample Rate | 1.95/sec |
| Health Score | 122% |
| Threads | 14 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 10 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 78-81 cores)</summary>

```
1796980768 81
1796980773 81
1796980778 81
1796980783 81
1796980788 81
1796980793 81
1796980798 81
1796980803 81
1796980808 81
1796980813 81
1796980818 81
1796980823 81
1796980828 78
1796980833 78
1796980838 78
1796980843 78
1796980848 78
1796980853 78
1796980858 78
1796980863 78
```
</details>

---

