---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 16:19:26 EST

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
| CPU Cores (start) | 66 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (2 unique values: 66-68 cores)</summary>

```
1797455729 66
1797455734 66
1797455739 66
1797455744 66
1797455749 66
1797455754 66
1797455759 66
1797455764 66
1797455769 66
1797455774 66
1797455779 66
1797455784 68
1797455789 68
1797455794 68
1797455799 68
1797455804 68
1797455809 68
1797455814 68
1797455819 68
1797455824 68
```
</details>

---

