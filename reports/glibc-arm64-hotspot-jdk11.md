---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 07:24:06 EST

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
| CPU Cores (start) | 38 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 94 |
| Sample Rate | 1.57/sec |
| Health Score | 98% |
| Threads | 8 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 11 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (2 unique values: 38-46 cores)</summary>

```
1797423629 38
1797423634 38
1797423639 38
1797423644 38
1797423649 46
1797423654 46
1797423659 46
1797423664 46
1797423669 46
1797423674 46
1797423679 46
1797423684 46
1797423689 46
1797423694 46
1797423699 46
1797423704 46
1797423709 46
1797423714 46
1797423719 46
1797423724 46
```
</details>

---

