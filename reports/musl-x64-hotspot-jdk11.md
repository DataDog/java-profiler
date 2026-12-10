---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 10:54:35 EST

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
| CPU Cores (start) | 75 |
| CPU Cores (end) | 94 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 12 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 10 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (6 unique values: 71-94 cores)</summary>

```
1796917637 75
1796917642 75
1796917647 75
1796917652 71
1796917657 71
1796917662 71
1796917667 71
1796917672 80
1796917677 80
1796917682 80
1796917687 80
1796917692 82
1796917697 82
1796917702 82
1796917707 82
1796917712 82
1796917717 85
1796917722 85
1796917727 85
1796917732 94
```
</details>

---

