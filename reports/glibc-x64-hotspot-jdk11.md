---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 10:07:21 EST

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
| CPU Cores (start) | 72 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 143 |
| Sample Rate | 2.38/sec |
| Health Score | 149% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 5 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 67-72 cores)</summary>

```
1797519769 72
1797519774 72
1797519779 72
1797519784 70
1797519789 70
1797519794 70
1797519799 70
1797519804 67
1797519809 67
1797519814 67
1797519819 67
1797519824 67
1797519829 69
1797519834 69
1797519839 69
1797519844 69
1797519849 69
1797519854 69
1797519859 69
1797519864 69
```
</details>

---

