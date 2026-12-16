---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 07:24:08 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 7 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 42-52 cores)</summary>

```
1797423622 52
1797423627 52
1797423632 52
1797423637 52
1797423642 52
1797423647 52
1797423652 52
1797423657 52
1797423662 52
1797423667 52
1797423672 52
1797423677 52
1797423682 52
1797423687 52
1797423692 52
1797423697 52
1797423702 52
1797423707 52
1797423712 52
1797423717 52
```
</details>

---

