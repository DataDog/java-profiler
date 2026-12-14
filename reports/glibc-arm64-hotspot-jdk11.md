---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 09:32:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 44 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 9 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 9 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (3 unique values: 44-56 cores)</summary>

```
1797258446 44
1797258451 44
1797258456 44
1797258461 44
1797258466 44
1797258471 44
1797258476 44
1797258481 44
1797258486 44
1797258491 51
1797258496 51
1797258501 51
1797258506 51
1797258511 51
1797258516 51
1797258521 51
1797258526 51
1797258531 51
1797258536 51
1797258541 51
```
</details>

---

