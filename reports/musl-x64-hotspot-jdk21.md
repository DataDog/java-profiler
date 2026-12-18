---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 11:22:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 89 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 45 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 85-94 cores)</summary>

```
1797610627 89
1797610632 89
1797610637 89
1797610642 91
1797610647 91
1797610652 91
1797610657 91
1797610662 91
1797610667 91
1797610672 94
1797610677 94
1797610682 94
1797610687 94
1797610692 94
1797610697 94
1797610702 94
1797610707 94
1797610712 94
1797610717 85
1797610722 85
```
</details>

---

