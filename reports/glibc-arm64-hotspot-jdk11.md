---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 14:03:29 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 103 |
| Sample Rate | 1.72/sec |
| Health Score | 108% |
| Threads | 9 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 9 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797447452 64
1797447457 64
1797447462 64
1797447467 64
1797447472 64
1797447477 64
1797447482 64
1797447487 64
1797447492 64
1797447497 64
1797447502 64
1797447507 64
1797447512 64
1797447517 64
1797447522 64
1797447527 64
1797447532 64
1797447537 64
1797447542 64
1797447547 64
```
</details>

---

