---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 14:15:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 60 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 8 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 10 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (3 unique values: 57-60 cores)</summary>

```
1796843451 60
1796843456 60
1796843461 60
1796843466 60
1796843471 60
1796843476 60
1796843481 60
1796843486 60
1796843491 60
1796843496 60
1796843501 60
1796843506 57
1796843511 57
1796843516 57
1796843521 57
1796843526 57
1796843531 57
1796843536 57
1796843541 59
1796843546 59
```
</details>

---

