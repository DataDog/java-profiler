---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 08:24:17 EST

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
| CPU Cores (start) | 45 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 11 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 43-54 cores)</summary>

```
1797945564 45
1797945569 45
1797945574 43
1797945579 43
1797945584 43
1797945589 43
1797945594 43
1797945599 43
1797945604 43
1797945609 43
1797945614 43
1797945619 43
1797945624 43
1797945629 43
1797945634 43
1797945639 43
1797945644 43
1797945649 43
1797945654 52
1797945659 52
```
</details>

---

