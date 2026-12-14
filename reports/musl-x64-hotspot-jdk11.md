---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 12:20:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 76 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 141 |
| Sample Rate | 2.35/sec |
| Health Score | 147% |
| Threads | 12 |
| Allocations | 37 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 66-76 cores)</summary>

```
1797268444 66
1797268449 66
1797268454 66
1797268459 66
1797268464 66
1797268469 66
1797268474 66
1797268479 66
1797268484 74
1797268489 74
1797268494 74
1797268499 74
1797268504 74
1797268509 76
1797268514 76
1797268519 76
1797268524 76
1797268529 76
1797268534 76
1797268539 76
```
</details>

---

