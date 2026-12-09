---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:46:40 EST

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
| CPU Cores (start) | 70 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 132 |
| Sample Rate | 2.20/sec |
| Health Score | 138% |
| Threads | 8 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 70-79 cores)</summary>

```
1796834549 70
1796834554 79
1796834559 79
1796834564 79
1796834569 79
1796834574 79
1796834579 79
1796834584 70
1796834589 70
1796834594 70
1796834599 70
1796834604 70
1796834609 70
1796834614 70
1796834619 73
1796834624 73
1796834629 73
1796834634 73
1796834639 73
1796834644 73
```
</details>

---

