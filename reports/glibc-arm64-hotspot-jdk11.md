---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 07:34:43 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 12 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 8 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (1 unique values: 12-12 cores)</summary>

```
1797942531 12
1797942536 12
1797942541 12
1797942546 12
1797942551 12
1797942556 12
1797942561 12
1797942566 12
1797942571 12
1797942576 12
1797942581 12
1797942586 12
1797942591 12
1797942596 12
1797942601 12
1797942606 12
1797942611 12
1797942616 12
1797942621 12
1797942626 12
```
</details>

---

