---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 07:47:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 56 |
| CPU Cores (end) | 59 |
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
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 29 |
| Sample Rate | 0.48/sec |
| Health Score | 30% |
| Threads | 8 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (3 unique values: 56-64 cores)</summary>

```
1796906634 56
1796906639 56
1796906644 56
1796906649 56
1796906654 56
1796906659 64
1796906664 64
1796906669 64
1796906674 64
1796906679 64
1796906684 64
1796906689 64
1796906694 64
1796906699 64
1796906704 64
1796906709 64
1796906714 59
1796906719 59
1796906724 59
1796906729 59
```
</details>

---

