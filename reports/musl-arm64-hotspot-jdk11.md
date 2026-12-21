---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 08:50:38 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 9 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 13 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797860784 30
1797860789 30
1797860794 30
1797860799 30
1797860804 30
1797860809 30
1797860814 30
1797860819 30
1797860824 30
1797860829 30
1797860834 30
1797860839 30
1797860844 30
1797860849 30
1797860854 30
1797860859 30
1797860865 30
1797860870 30
1797860875 30
1797860880 30
```
</details>

---

