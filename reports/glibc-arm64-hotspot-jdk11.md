---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-22 08:24:15 EST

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
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 9 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 7 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797945589 64
1797945594 64
1797945599 64
1797945604 64
1797945609 64
1797945614 64
1797945619 64
1797945624 64
1797945629 64
1797945634 64
1797945639 64
1797945644 64
1797945649 64
1797945654 64
1797945659 64
1797945664 64
1797945669 64
1797945674 64
1797945679 64
1797945684 64
```
</details>

---

