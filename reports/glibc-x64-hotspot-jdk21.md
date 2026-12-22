---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 07:31:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 28 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 8 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 6 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 26-37 cores)</summary>

```
1797942446 28
1797942451 28
1797942456 28
1797942461 26
1797942466 26
1797942471 26
1797942476 26
1797942481 26
1797942486 26
1797942491 30
1797942496 30
1797942501 34
1797942506 34
1797942511 34
1797942516 34
1797942521 34
1797942526 34
1797942531 34
1797942536 34
1797942541 34
```
</details>

---

