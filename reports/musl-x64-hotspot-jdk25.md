---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 11:49:23 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 80 |
| CPU Cores (end) | 80 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 86 |
| Sample Rate | 1.43/sec |
| Health Score | 89% |
| Threads | 9 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (2 unique values: 80-82 cores)</summary>

```
1796834648 80
1796834653 80
1796834658 80
1796834663 80
1796834668 80
1796834673 80
1796834678 80
1796834684 80
1796834689 80
1796834694 80
1796834699 82
1796834704 82
1796834709 82
1796834714 82
1796834719 82
1796834724 82
1796834729 82
1796834734 82
1796834739 82
1796834744 82
```
</details>

---

