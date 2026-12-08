---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-08 12:30:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 86 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1091 |
| Sample Rate | 18.18/sec |
| Health Score | 1136% |
| Threads | 12 |
| Allocations | 0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1165 |
| Sample Rate | 19.42/sec |
| Health Score | 1214% |
| Threads | 16 |
| Allocations | 0 |

<details>
<summary>CPU Timeline (4 unique values: 79-86 cores)</summary>

```
1796750832 86
1796750837 83
1796750842 83
1796750847 81
1796750852 81
1796750857 81
1796750862 81
1796750867 81
1796750873 81
1796750878 81
1796750883 81
1796750888 81
1796750893 81
1796750898 81
1796750903 81
1796750908 81
1796750913 81
1796750918 81
1796750923 81
1796750928 81
```
</details>

---

