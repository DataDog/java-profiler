---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 12:30:48 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 34 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1232 |
| Sample Rate | 20.53/sec |
| Health Score | 1283% |
| Threads | 14 |
| Allocations | 759 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1474 |
| Sample Rate | 24.57/sec |
| Health Score | 1536% |
| Threads | 17 |
| Allocations | 805 |

<details>
<summary>CPU Timeline (2 unique values: 34-64 cores)</summary>

```
1796750788 34
1796750793 34
1796750798 34
1796750803 34
1796750808 34
1796750813 34
1796750818 34
1796750823 34
1796750828 34
1796750833 34
1796750838 34
1796750843 34
1796750848 34
1796750853 34
1796750858 34
1796750863 34
1796750868 64
1796750873 64
1796750878 64
1796750883 64
```
</details>

---

