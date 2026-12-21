---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 13:19:39 EST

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
| CPU Cores (start) | 63 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 162 |
| Sample Rate | 2.70/sec |
| Health Score | 169% |
| Threads | 13 |
| Allocations | 39 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 47 |
| Sample Rate | 0.78/sec |
| Health Score | 49% |
| Threads | 11 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (2 unique values: 61-63 cores)</summary>

```
1797876780 63
1797876785 63
1797876790 63
1797876795 63
1797876800 61
1797876805 61
1797876810 61
1797876815 61
1797876820 61
1797876825 61
1797876830 61
1797876836 61
1797876841 61
1797876846 61
1797876851 61
1797876856 61
1797876861 61
1797876866 61
1797876871 61
1797876876 61
```
</details>

---

