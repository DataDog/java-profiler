---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 06:05:01 EST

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
| CPU Cores (start) | 74 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 71 |
| Sample Rate | 1.18/sec |
| Health Score | 74% |
| Threads | 11 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 74-87 cores)</summary>

```
1796900466 74
1796900471 74
1796900476 74
1796900481 74
1796900486 76
1796900491 76
1796900496 76
1796900501 76
1796900506 76
1796900511 76
1796900516 76
1796900521 85
1796900526 85
1796900531 85
1796900536 85
1796900541 85
1796900546 85
1796900551 85
1796900556 85
1796900561 85
```
</details>

---

