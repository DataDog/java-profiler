---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 00:03:41 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 71 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (5 unique values: 59-71 cores)</summary>

```
1797915541 71
1797915546 71
1797915551 71
1797915556 62
1797915561 62
1797915566 62
1797915571 62
1797915576 64
1797915581 64
1797915586 68
1797915591 68
1797915596 68
1797915601 68
1797915606 68
1797915611 68
1797915616 68
1797915621 68
1797915626 59
1797915631 59
1797915636 59
```
</details>

---

