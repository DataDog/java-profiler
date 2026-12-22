---
layout: default
title: glibc-arm64-zing-jdk21
---

## glibc-arm64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-22 07:31:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 24 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 162 |
| Sample Rate | 2.70/sec |
| Health Score | 169% |
| Threads | 8 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 5 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 24-64 cores)</summary>

```
1797942522 24
1797942527 24
1797942532 24
1797942537 24
1797942542 24
1797942547 24
1797942552 44
1797942557 44
1797942562 44
1797942567 44
1797942572 44
1797942577 44
1797942582 44
1797942587 44
1797942592 44
1797942597 44
1797942602 44
1797942607 44
1797942612 44
1797942617 44
```
</details>

---

