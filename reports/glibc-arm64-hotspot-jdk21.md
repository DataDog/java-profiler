---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 08:24:15 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 10 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 9 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797945634 30
1797945639 30
1797945644 30
1797945649 30
1797945654 30
1797945659 30
1797945664 30
1797945669 30
1797945674 30
1797945679 30
1797945684 30
1797945689 30
1797945694 30
1797945699 30
1797945704 30
1797945709 30
1797945714 30
1797945719 30
1797945724 30
1797945729 30
```
</details>

---

