---
layout: default
title: glibc-x64-zing-jdk21
---

## glibc-x64-zing-jdk21 - ✅ PASS

**Date:** 2026-12-22 05:56:46 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 66 |
| CPU Cores (end) | 20 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 136 |
| Sample Rate | 2.27/sec |
| Health Score | 142% |
| Threads | 9 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 28 |
| Sample Rate | 0.47/sec |
| Health Score | 29% |
| Threads | 8 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (5 unique values: 28-70 cores)</summary>

```
1797936752 66
1797936757 66
1797936762 68
1797936767 68
1797936772 70
1797936777 70
1797936782 70
1797936787 70
1797936792 40
1797936797 40
1797936802 40
1797936807 40
1797936812 40
1797936817 40
1797936822 40
1797936827 40
1797936832 40
1797936837 40
1797936842 40
1797936847 40
```
</details>

---

