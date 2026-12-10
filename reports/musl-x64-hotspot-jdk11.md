---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 13:40:24 EST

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
| CPU Cores (start) | 49 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 138 |
| Sample Rate | 2.30/sec |
| Health Score | 144% |
| Threads | 13 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 47-49 cores)</summary>

```
1796927742 49
1796927747 49
1796927752 49
1796927757 49
1796927762 49
1796927767 47
1796927772 47
1796927777 47
1796927782 47
1796927787 47
1796927792 47
1796927797 47
1796927802 47
1796927807 47
1796927812 47
1796927817 47
1796927822 47
1796927827 47
1796927832 47
1796927837 47
```
</details>

---

