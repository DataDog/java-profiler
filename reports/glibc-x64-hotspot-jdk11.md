---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 04:25:23 EST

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
| CPU Cores (start) | 88 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 157 |
| Sample Rate | 2.62/sec |
| Health Score | 164% |
| Threads | 12 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (6 unique values: 58-94 cores)</summary>

```
1796980846 88
1796980851 88
1796980856 86
1796980861 86
1796980866 86
1796980871 86
1796980876 86
1796980881 88
1796980886 88
1796980891 92
1796980896 92
1796980901 94
1796980906 94
1796980911 94
1796980916 92
1796980921 92
1796980926 92
1796980931 92
1796980936 92
1796980941 92
```
</details>

---

