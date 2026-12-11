---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 10:59:26 EST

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
| CPU Cores (start) | 71 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 10 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 12 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (2 unique values: 62-71 cores)</summary>

```
1797004414 71
1797004419 71
1797004424 62
1797004429 62
1797004434 62
1797004439 62
1797004444 62
1797004449 62
1797004454 62
1797004459 62
1797004464 62
1797004469 62
1797004474 62
1797004479 62
1797004484 62
1797004489 62
1797004494 62
1797004499 62
1797004504 62
1797004509 62
```
</details>

---

