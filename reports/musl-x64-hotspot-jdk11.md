---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 05:58:23 EST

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
| CPU Cores (start) | 9 |
| CPU Cores (end) | 40 |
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
| Allocations | 51 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 11 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 9-42 cores)</summary>

```
1796640687 9
1796640692 9
1796640697 9
1796640702 9
1796640707 9
1796640712 42
1796640717 42
1796640722 40
1796640727 40
1796640732 40
1796640737 40
1796640742 40
1796640747 40
1796640752 40
1796640757 40
1796640762 40
1796640767 40
1796640772 40
1796640777 40
1796640782 40
```
</details>

---

