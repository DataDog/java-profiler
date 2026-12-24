---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-24 05:54:24 EST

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
| CPU Cores (start) | 78 |
| CPU Cores (end) | 48 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 48-78 cores)</summary>

```
1798109356 78
1798109361 78
1798109366 78
1798109371 78
1798109376 78
1798109381 78
1798109386 78
1798109391 78
1798109396 78
1798109401 57
1798109406 57
1798109411 57
1798109416 57
1798109421 57
1798109426 57
1798109431 57
1798109437 57
1798109442 57
1798109447 57
1798109452 57
```
</details>

---

