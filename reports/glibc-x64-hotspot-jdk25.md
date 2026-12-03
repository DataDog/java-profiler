---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-03 05:54:06 EST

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
| CPU Cores (start) | 70 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 8 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 9 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (3 unique values: 70-96 cores)</summary>

```
1796295062 70
1796295067 70
1796295072 70
1796295077 70
1796295082 70
1796295087 70
1796295092 70
1796295097 70
1796295102 70
1796295107 70
1796295112 70
1796295117 70
1796295122 70
1796295127 70
1796295132 70
1796295137 79
1796295142 79
1796295147 79
1796295152 79
1796295157 79
```
</details>

---

