---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 11:50:03 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 62 |
| CPU Cores (end) | 63 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 9 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 54-63 cores)</summary>

```
1796921121 62
1796921126 62
1796921131 62
1796921136 62
1796921141 62
1796921146 62
1796921151 62
1796921156 62
1796921161 62
1796921166 60
1796921171 60
1796921176 60
1796921181 60
1796921186 62
1796921191 62
1796921196 54
1796921201 54
1796921206 54
1796921211 54
1796921216 54
```
</details>

---

