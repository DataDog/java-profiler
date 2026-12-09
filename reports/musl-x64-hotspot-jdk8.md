---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 14:16:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 83 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 158 |
| Sample Rate | 2.63/sec |
| Health Score | 164% |
| Threads | 9 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 152 |
| Sample Rate | 2.53/sec |
| Health Score | 158% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (3 unique values: 83-87 cores)</summary>

```
1796843589 83
1796843594 83
1796843599 83
1796843604 83
1796843609 83
1796843614 83
1796843619 83
1796843624 83
1796843629 83
1796843634 83
1796843639 83
1796843644 83
1796843649 85
1796843654 85
1796843659 85
1796843664 85
1796843669 85
1796843674 85
1796843679 85
1796843684 85
```
</details>

---

