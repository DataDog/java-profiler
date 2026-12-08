---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-08 08:15:44 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 84 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (6 unique values: 69-84 cores)</summary>

```
1796735441 84
1796735446 84
1796735451 84
1796735456 84
1796735461 84
1796735466 84
1796735471 82
1796735476 82
1796735481 82
1796735486 82
1796735491 82
1796735496 73
1796735501 73
1796735506 73
1796735511 73
1796735516 73
1796735521 71
1796735526 71
1796735531 69
1796735536 69
```
</details>

---

