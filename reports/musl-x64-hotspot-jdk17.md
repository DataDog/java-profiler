---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-16 17:58:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 73 |
| CPU Cores (end) | 57 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 11 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 7 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (6 unique values: 55-77 cores)</summary>

```
1797461501 73
1797461506 73
1797461511 73
1797461516 56
1797461521 56
1797461526 58
1797461531 58
1797461536 58
1797461541 58
1797461546 58
1797461551 58
1797461556 77
1797461561 77
1797461566 77
1797461571 77
1797461576 55
1797461581 55
1797461586 57
1797461591 57
1797461596 57
```
</details>

---

