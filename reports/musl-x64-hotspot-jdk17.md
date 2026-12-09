---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 19:44:09 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 40 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 10 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (4 unique values: 34-44 cores)</summary>

```
1796776702 40
1796776707 40
1796776712 40
1796776717 42
1796776722 42
1796776727 42
1796776732 42
1796776737 42
1796776742 42
1796776747 42
1796776752 42
1796776757 40
1796776762 40
1796776767 42
1796776772 42
1796776777 42
1796776782 42
1796776787 42
1796776792 42
1796776797 42
```
</details>

---

