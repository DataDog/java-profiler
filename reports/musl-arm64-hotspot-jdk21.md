---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 07:34:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 56 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (4 unique values: 51-60 cores)</summary>

```
1797942496 56
1797942501 51
1797942506 51
1797942511 51
1797942516 51
1797942521 59
1797942526 59
1797942531 59
1797942536 59
1797942541 59
1797942546 59
1797942551 59
1797942556 59
1797942561 60
1797942566 60
1797942571 60
1797942576 60
1797942581 60
1797942586 60
1797942591 60
```
</details>

---

