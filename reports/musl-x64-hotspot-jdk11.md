---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 10:56:33 EST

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
| CPU Cores (start) | 91 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 144 |
| Sample Rate | 2.40/sec |
| Health Score | 150% |
| Threads | 10 |
| Allocations | 46 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 75-91 cores)</summary>

```
1796917697 91
1796917702 91
1796917707 91
1796917712 91
1796917717 91
1796917722 91
1796917727 91
1796917732 91
1796917737 91
1796917742 91
1796917748 91
1796917753 91
1796917758 91
1796917763 91
1796917768 91
1796917773 83
1796917778 83
1796917783 83
1796917788 83
1796917793 83
```
</details>

---

