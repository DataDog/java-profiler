---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 11:00:36 EST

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
| CPU Cores (start) | 43 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 12 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 9 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (5 unique values: 34-69 cores)</summary>

```
1797954965 43
1797954970 43
1797954975 34
1797954980 34
1797954985 34
1797954990 43
1797954995 43
1797955000 34
1797955005 34
1797955010 34
1797955015 34
1797955020 34
1797955025 34
1797955030 43
1797955035 43
1797955040 43
1797955045 51
1797955050 51
1797955055 69
1797955060 69
```
</details>

---

