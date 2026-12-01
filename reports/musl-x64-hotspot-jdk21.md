---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-01 13:22:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 85 |
| CPU Cores (end) | 86 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 10 |
| Allocations | 71 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (4 unique values: 85-94 cores)</summary>

```
1796149048 85
1796149053 85
1796149058 85
1796149063 85
1796149068 85
1796149073 85
1796149078 85
1796149083 85
1796149088 85
1796149093 87
1796149098 87
1796149103 87
1796149108 87
1796149113 87
1796149118 87
1796149123 87
1796149128 87
1796149133 85
1796149138 85
1796149143 85
```
</details>

---

