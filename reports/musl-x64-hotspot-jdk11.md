---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 11:49:24 EST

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
| CPU Cores (start) | 76 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 10 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (4 unique values: 76-96 cores)</summary>

```
1797439444 76
1797439449 76
1797439454 76
1797439459 76
1797439464 76
1797439469 76
1797439474 76
1797439479 76
1797439484 76
1797439489 76
1797439494 76
1797439499 76
1797439504 76
1797439509 85
1797439514 85
1797439519 87
1797439524 87
1797439529 96
1797439534 96
1797439539 96
```
</details>

---

