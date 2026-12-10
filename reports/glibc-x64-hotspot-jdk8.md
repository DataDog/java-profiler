---
layout: default
title: glibc-x64-hotspot-jdk8
---

## glibc-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-10 13:44:57 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 183 |
| Sample Rate | 3.05/sec |
| Health Score | 191% |
| Threads | 13 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 15 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 61-67 cores)</summary>

```
1796928097 61
1796928102 61
1796928107 61
1796928112 61
1796928117 61
1796928122 62
1796928127 62
1796928132 62
1796928137 62
1796928142 62
1796928147 62
1796928152 62
1796928157 62
1796928162 62
1796928167 62
1796928172 62
1796928177 65
1796928182 65
1796928187 67
1796928192 67
```
</details>

---

