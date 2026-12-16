---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 17:57:45 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 14 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 33 |
| Sample Rate | 0.55/sec |
| Health Score | 34% |
| Threads | 10 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1797461506 64
1797461511 64
1797461516 64
1797461521 64
1797461526 64
1797461531 64
1797461536 64
1797461541 64
1797461546 59
1797461551 59
1797461556 54
1797461561 54
1797461566 54
1797461571 54
1797461576 54
1797461581 54
1797461586 54
1797461591 54
1797461596 54
1797461601 54
```
</details>

---

