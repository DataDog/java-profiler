---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 08:04:27 EST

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
| CPU Cores (start) | 58 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 10 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (5 unique values: 40-67 cores)</summary>

```
1797512446 58
1797512451 58
1797512456 58
1797512461 58
1797512466 58
1797512471 58
1797512476 58
1797512481 58
1797512486 67
1797512492 67
1797512497 67
1797512502 67
1797512507 49
1797512512 49
1797512517 49
1797512522 49
1797512527 49
1797512532 49
1797512537 49
1797512542 49
```
</details>

---

