---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-14 08:26:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 40 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 73 |
| Sample Rate | 1.22/sec |
| Health Score | 76% |
| Threads | 8 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (4 unique values: 35-52 cores)</summary>

```
1797254551 47
1797254557 47
1797254562 47
1797254567 47
1797254572 47
1797254577 47
1797254582 47
1797254587 52
1797254592 52
1797254597 35
1797254602 35
1797254607 35
1797254612 35
1797254617 35
1797254622 35
1797254627 35
1797254632 35
1797254637 35
1797254642 35
1797254647 35
```
</details>

---

