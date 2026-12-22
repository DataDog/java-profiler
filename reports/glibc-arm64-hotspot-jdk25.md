---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-22 07:34:43 EST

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
| CPU Cores (start) | 44 |
| CPU Cores (end) | 55 |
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
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 44-60 cores)</summary>

```
1797942514 44
1797942519 44
1797942524 44
1797942529 44
1797942534 44
1797942539 44
1797942544 44
1797942549 44
1797942554 44
1797942559 44
1797942564 60
1797942569 60
1797942574 60
1797942579 60
1797942584 60
1797942589 60
1797942594 60
1797942599 60
1797942604 60
1797942609 60
```
</details>

---

