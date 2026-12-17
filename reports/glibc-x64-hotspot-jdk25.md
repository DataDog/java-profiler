---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 08:09:11 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 66 |
| Sample Rate | 1.10/sec |
| Health Score | 69% |
| Threads | 10 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 7 |
| Sample Rate | 0.12/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (2 unique values: 30-32 cores)</summary>

```
1797512732 30
1797512737 30
1797512742 30
1797512747 30
1797512752 30
1797512757 30
1797512762 30
1797512767 30
1797512772 30
1797512777 30
1797512782 30
1797512787 30
1797512792 32
1797512797 32
1797512802 32
1797512807 32
1797512812 32
1797512817 32
1797512822 32
1797512827 32
```
</details>

---

