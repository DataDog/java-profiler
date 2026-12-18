---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-18 07:07:13 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 54 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 11 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (5 unique values: 54-74 cores)</summary>

```
1797595417 54
1797595422 54
1797595427 54
1797595432 54
1797595437 54
1797595442 54
1797595447 54
1797595452 54
1797595457 54
1797595462 54
1797595467 54
1797595472 54
1797595477 67
1797595482 67
1797595487 65
1797595492 65
1797595497 65
1797595502 65
1797595507 65
1797595512 65
```
</details>

---

