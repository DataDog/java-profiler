---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-16 13:45:02 EST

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
| CPU Cores (start) | 60 |
| CPU Cores (end) | 51 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 10 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 8 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (6 unique values: 51-61 cores)</summary>

```
1797446390 60
1797446395 58
1797446400 58
1797446405 58
1797446410 58
1797446415 58
1797446420 58
1797446425 59
1797446430 59
1797446435 59
1797446440 61
1797446445 61
1797446450 59
1797446455 59
1797446460 51
1797446465 51
1797446470 53
1797446475 53
1797446480 53
1797446485 53
```
</details>

---

