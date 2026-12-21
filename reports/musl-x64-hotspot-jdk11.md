---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 09:23:08 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 23 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 9 |
| Allocations | 50 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 18-32 cores)</summary>

```
1797862714 32
1797862719 32
1797862724 32
1797862729 32
1797862734 32
1797862739 32
1797862744 32
1797862749 32
1797862754 32
1797862759 27
1797862764 27
1797862769 27
1797862774 27
1797862779 27
1797862784 27
1797862789 27
1797862794 27
1797862799 18
1797862804 18
1797862809 18
```
</details>

---

